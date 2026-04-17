#!/usr/bin/env python3
"""
ESP32-CAM Cloudflare Proxy - Auto-Discover Edition
===================================================
Automatically finds your ESP32-CAM on the network.
No need to manually update the IP address ever again!

HOW TO USE:
  Just double-click start_global.bat — it does everything!
"""

import http.client
import http.server
import socket
import sys
import concurrent.futures

def get_local_subnet():
    """Automatically discover the laptop's current WiFi subnet."""
    try:
        # Dummy connection to force Windows to give us the active local IP
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(("8.8.8.8", 80))
        local_ip = s.getsockname()[0]
        s.close()
        # Return first 3 numbers (e.g., "192.168.1" from "192.168.1.50")
        return ".".join(local_ip.split('.')[:3])
    except Exception:
        return "192.168.1"  # Fallback

# Automatically get the current network subnet
SUBNET = get_local_subnet()

PROXY_PORT = 8080

# Cloudflare headers that overflow the ESP32's 1024-byte limit
CF_HEADERS_TO_STRIP = {
    'cf-ray', 'cf-connecting-ip', 'cf-visitor', 'cf-ipcountry',
    'cf-warp-tag-id', 'cf-pseudo-ipv4', 'cdn-loop',
    'x-forwarded-for', 'x-forwarded-proto', 'x-forwarded-host',
    'x-real-ip', 'true-client-ip',
}

# Will be set by find_esp32()
ESP32_HOST = None
ESP32_PORT = 80


def check_host(ip):
    """Check if a single IP is the ESP32-CAM."""
    try:
        s = socket.socket()
        s.settimeout(0.4)
        s.connect((ip, 80))
        s.close()
        # Confirm it is the ESP32 by checking the page title
        conn = http.client.HTTPConnection(ip, 80, timeout=2)
        conn.request("GET", "/", headers={"Connection": "close"})
        resp = conn.getresponse()
        body = resp.read(300).decode("utf-8", errors="ignore")
        conn.close()
        if "ROBOVIEW" in body or "ESP32" in body or "4WD" in body:
            return ip
    except Exception:
        pass
    return None


def find_esp32():
    """Scan the entire subnet to find the ESP32-CAM automatically."""
    print(" Scanning network for ESP32-CAM (this takes ~5 seconds)...")
    ips = ["{}.{}".format(SUBNET, i) for i in range(1, 255)]
    with concurrent.futures.ThreadPoolExecutor(max_workers=80) as ex:
        results = list(ex.map(check_host, ips))
    found = [r for r in results if r]
    return found[0] if found else None


from http.server import ThreadingHTTPServer

class StripProxy(http.server.BaseHTTPRequestHandler):

    def do_GET(self):
        clean_headers = {}
        total_size = 0
        for key, val in self.headers.items():
            if key.lower() not in CF_HEADERS_TO_STRIP:
                clean_headers[key] = val
                total_size += len(key) + len(val) + 4
        clean_headers['Connection'] = 'close'

        print("  -> {} {}  ({} bytes)".format(
            self.command, self.path, total_size), flush=True)

        try:
            # Map MJPEG /stream requests directly to ESP32 Port 81
            target_port = 81 if self.path.startswith('/stream') else 80
            timeout_sec = 120 if target_port == 81 else 15
            
            conn = http.client.HTTPConnection(ESP32_HOST, target_port, timeout=timeout_sec)
            conn.request("GET", self.path, headers=clean_headers)
            resp = conn.getresponse()
            self.send_response(resp.status)
            for k, v in resp.getheaders():
                if k.lower() != 'transfer-encoding':
                    self.send_header(k, v)
            self.end_headers()
            
            # Stream the body in chunks using explicit flushing for zero-lag MJPEG
            while True:
                chunk = resp.read(8192)
                if not chunk:
                    break
                self.wfile.write(chunk)
                if target_port == 81:
                    self.wfile.flush()  # Force push to Cloudflare immediately
            conn.close()
        except BrokenPipeError:
            pass
        except OSError:
            pass  # WinError 10053 - normal when ESP32 closes connection
        except Exception as e:
            print("  ERROR: {}".format(e), flush=True)
            try:
                self.send_error(502, str(e))
            except Exception:
                pass

    def log_message(self, fmt, *args):
        pass


def main():
    global ESP32_HOST

    print("=" * 55)
    print("  ESP32-CAM Cloudflare Proxy - High Speed MJPEG Edition")
    print("=" * 55)
    print()

    # Auto-discover the ESP32
    ESP32_HOST = find_esp32()

    if not ESP32_HOST:
        print()
        print("  ERROR: Could not find ESP32-CAM on the network!")
        print()
        print("  Make sure:")
        print("  1. The ESP32-CAM is powered on")
        print("  2. It is connected to the same WiFi as this laptop")
        print("  3. Wait 15 seconds after powering on, then try again")
        print()
        input("  Press ENTER to close...")
        sys.exit(1)

    print()
    print("  [OK] Found ESP32-CAM at: http://{}".format(ESP32_HOST))
    print("  [OK] Proxy running on:   http://127.0.0.1:{}".format(PROXY_PORT))
    print()
    print("  Cloudflare tunnel is permanently active in the background.")
    print("  Link: https://rover.buildwithparth.xyz")
    print("=" * 55)
    print()

    try:
        # Use ThreadingHTTPServer so the infinite MJPEG stream doesn't block UI buttons!
        server = ThreadingHTTPServer(('0.0.0.0', PROXY_PORT), StripProxy)
        server.serve_forever()
    except KeyboardInterrupt:
        print("\n  Proxy stopped.")
        sys.exit(0)


if __name__ == '__main__':
    main()
