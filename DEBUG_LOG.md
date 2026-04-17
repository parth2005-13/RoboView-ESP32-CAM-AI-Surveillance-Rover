# ESP32-CAM 4WD Robot — Debug Log & Solutions

A complete record of every bug, problem, and fix encountered during this project.
Use this as a reference to understand the "why" behind each issue.

---

## Table of Contents

1. [B1 — Wire.begin() Ignored Custom I2C Pins](#b1--wirebegin-ignored-custom-i2c-pins)
2. [B2 — setChannel() ON/OFF Logic Inverted](#b2--setchannel-onoff-logic-inverted)
3. [B3 — Unused sensor_t Variable in cmd_handler](#b3--unused-sensor_t-variable-in-cmd_handler)
4. [B4 — PWM Frequency 1000Hz Caused Motor Whine](#b4--pwm-frequency-1000hz-caused-motor-whine)
5. [B5 — FRAMESIZE_SVGA Crashed Without PSRAM](#b5--framesize_svga-crashed-without-psram)
6. [B6 — Speed Not Refreshed on Direction Change](#b6--speed-not-refreshed-on-direction-change)
7. [B7 — Stream URL Broke if Page Had a Path](#b7--stream-url-broke-if-page-had-a-path)
8. [B8 — WiFi Disconnects After a Few Minutes](#b8--wifi-disconnects-after-a-few-minutes)
9. [B9 — Forward/Backward Buttons Swapped with Left/Right](#b9--forwardbackward-buttons-swapped-with-leftright)
10. [B10 — Touch/Mouse Double-Firing on Mobile](#b10--touchmouse-double-firing-on-mobile)
11. [B11 — Motor Watchdog Too Aggressive (500ms)](#b11--motor-watchdog-too-aggressive-500ms)
12. [B12 — HTTP Connection Exhaustion (Buttons Stop After Minutes)](#b12--http-connection-exhaustion-buttons-stop-after-minutes)
13. [B13 — Motors Running in Reverse (Both Channels)](#b13--motors-running-in-reverse-both-channels)

14. [B14 — SD Card Fails to Mount on Programmer Board](#b14--sd-card-fails-to-mount-on-programmer-board)
15. [B15 — ESP32 Reboots When WiFi/Motors Start (Brownout)](#b15--esp32-reboots-when-wifimotors-start-brownout)
16. [B16 — Direction Buttons Mapped Incorrectly](#b16--direction-buttons-mapped-incorrectly)
17. [B17 — Erratic Motor Behavior on L298N OUT3/OUT4](#b17--erratic-motor-behavior-on-l298n-out3out4)
18. [B18 — Angle Rotation Blocks the Web Server](#b18--angle-rotation-blocks-the-web-server)
19. [B19 — VGA Resolution Causes Stream Lag](#b19--vga-resolution-causes-stream-lag)
20. [B20 — HTTP Polling Floods ESP32 (Button Lag)](#b20--http-polling-floods-esp32-button-lag)
21. [B21 — Edge Impulse Library Header Rename](#b21--edge-impulse-library-header-rename)
22. [B22 — Cloudflare Tunnel "Header Fields Too Long" (HTTP 431)](#b22--cloudflare-tunnel-header-fields-too-long-http-431)
23. [B23 — max_uri_handlers Overflow Crashes Server](#b23--max_uri_handlers-overflow-crashes-server)
24. [B24 — GPIO 4 Flashlight Blocked by SD_MMC](#b24--gpio-4-flashlight-blocked-by-sd_mmc)
25. [B25 — Cloudflare/Proxy IPv6 vs IPv4 Mismatch](#b25--cloudflareproxy-ipv6-vs-ipv4-mismatch)
26. [B26 — HTTPS Frame Polling Too Fast for Internet Tunnel](#b26--https-frame-polling-too-fast-for-internet-tunnel)

---

## B1 — Wire.begin() Ignored Custom I2C Pins

**Symptom:** PCA9685 not responding. I2C communication fails silently.

**Root cause:**
`Wire.begin()` without arguments uses ESP32 default I2C pins (GPIO 21 SDA, GPIO 22 SCL).
On the ESP32-CAM AI Thinker, GPIO 21 and 22 are used by the camera. We need GPIO 14 (SDA)
and GPIO 15 (SCL) for I2C, but the default `Wire.begin()` ignores custom pins.

**Why it's confusing:**
The code *looked* correct — PCA9685 was initialized, no compile errors.
But the I2C bus was talking on the wrong pins, so PCA9685 never heard anything.

**Fix:**
```cpp
// WRONG — uses default pins 21/22 (camera pins!)
Wire.begin();

// CORRECT — explicitly pass SDA and SCL
#define I2C_SDA 14
#define I2C_SCL 15
Wire.begin(I2C_SDA, I2C_SCL);
```

**Lesson:** On ESP32-CAM, always pass pin numbers explicitly to `Wire.begin()`.
Never rely on defaults because most GPIOs are used by the camera.

---

## B2 — setChannel() ON/OFF Logic Inverted

**Symptom:** Motors behave opposite to expected — "forward" makes them go backward, "stop" makes them spin.

**Root cause:**
The PCA9685 `setPWM()` function has a non-obvious API:
```
setPWM(channel, on_tick, off_tick)
```
- **Full ON:**  `setPWM(ch, 4096, 0)` — special mode, output always HIGH
- **Full OFF:** `setPWM(ch, 0, 4096)` — special mode, output always LOW

The original code had these **backwards**, so "HIGH" was actually sending LOW to L298N and vice versa.

**Fix:**
```cpp
void setChannel(uint8_t ch, bool state) {
  if (state)
    pca.setPWM(ch, 4096, 0);  // Full ON  (HIGH to L298N)
  else
    pca.setPWM(ch, 0, 4096);  // Full OFF (LOW to L298N)
}
```

**Lesson:** The PCA9685 `setPWM(ch, 4096, 0)` means "turn on at tick 4096 (immediately), turn off at tick 0 (never)".
The 4096 value is a special flag meaning "always on" — it does NOT mean "turn on at tick 4096 of the cycle."

---

## B3 — Unused sensor_t Variable in cmd_handler

**Symptom:** Compile warning (or potential crash) from unused camera sensor variable.

**Root cause:**
The cmd_handler (which only processes motor commands) contained:
```cpp
sensor_t *s = esp_camera_sensor_get();
```
This was copy-pasted from a camera settings example. It creates a pointer to the camera sensor
object but never uses it. On some builds it wastes stack space or triggers warnings.

**Fix:** Removed the line entirely. The cmd_handler only needs to parse motor commands.

**Lesson:** Don't copy-paste camera configuration code into motor control handlers.
Keep each handler focused on its single responsibility.

---

## B4 — PWM Frequency 1000Hz Caused Motor Whine

**Symptom:** Motors make an annoying high-pitched whine during operation.

**Root cause:**
1000Hz PWM frequency falls in the audible range (20Hz–20kHz). The L298N H-bridge
switches the motor windings on/off at this frequency, and the motor coils vibrate like a speaker.

**Why 100Hz works:**
- 100Hz is below the most audible range of motor whine
- L298N + DC gear motors respond well to 100Hz (not too slow to be jerky, not too fast to cause switching losses)
- Some tutorials use 1000Hz because it works for servo motors — but DC motors via H-bridge behave differently

**Fix:**
```cpp
// WRONG — audible whine
pca.setPWMFreq(1000);

// CORRECT — silent, smooth motor control
pca.setPWMFreq(100);
```

**Lesson:** Match PWM frequency to your motor driver. L298N + DC motors → 50-200Hz.
Servo motors → 50Hz. LED dimming → 1000Hz+ is fine.

---

## B5 — FRAMESIZE_SVGA Crashed Without PSRAM

**Symptom:** ESP32-CAM reboots immediately after camera init, or camera init returns error.

**Root cause:**
SVGA (800×600) requires ~960KB of frame buffer memory. The ESP32 only has 520KB of internal RAM.
The frame buffer MUST be in PSRAM (4MB external RAM). If PSRAM is not available (or not detected),
requesting SVGA causes a memory allocation failure → crash.

**Fix:**
```cpp
if (psramFound()) {
  config.frame_size = FRAMESIZE_VGA;   // 640x480, fits in PSRAM
  config.jpeg_quality = 10;
  config.fb_count = 2;                 // Double buffer for smooth streaming
} else {
  config.frame_size = FRAMESIZE_QVGA;  // 320x240, fits in internal RAM
  config.jpeg_quality = 12;
  config.fb_count = 1;                 // Single buffer to save memory
}
```

**Lesson:** Always check `psramFound()` and set frame size accordingly.
Even with PSRAM, VGA (640×480) is safer than SVGA (800×600) for streaming because
it uses less bandwidth and processes faster.

---

## B6 — Speed Not Refreshed on Direction Change

**Symptom:** After changing direction, motors run at wrong speed or don't move.

**Root cause:**
The direction functions (moveForward, turnLeft, etc.) only set IN1-IN4 for direction.
The speed (ENA/ENB PWM values) was set separately and not re-applied.
If direction changes happened while PCA9685 channels were in a transitional state,
the enable channels could end up with stale or zero PWM values.

**Fix:**
```cpp
void moveForward() {
  setChannel(IN1_CH, false);
  setChannel(IN2_CH, true);
  setChannel(IN3_CH, false);
  setChannel(IN4_CH, true);
  applySpeed();  // Always re-apply speed after setting direction
}
```

`applySpeed()` is now called at the end of EVERY direction function.

**Lesson:** When controlling H-bridge motors, always set direction FIRST, then speed.
The enable pins (ENA/ENB) should be written last to ensure the direction pins are stable
before power is applied.

---

## B7 — Stream URL Broke if Page Had a Path

**Symptom:** Camera stream loads when accessing `http://192.168.1.100` but fails on
`http://192.168.1.100/` or `http://192.168.1.100/index`.

**Root cause:**
Original code built the stream URL using `window.location.href`:
```javascript
// WRONG — includes path, creates URLs like http://192.168.1.100/stream:81
var streamUrl = window.location.href + ":81/stream";
```

**Fix:**
```javascript
// CORRECT — uses hostname only, always produces http://192.168.1.100:81/stream
document.getElementById("stream").src =
  window.location.protocol + "//" + window.location.hostname + ":81/stream";
```

**Lesson:** `window.location.hostname` returns just the IP/domain without path, port, or protocol.
Use it when constructing URLs to other ports on the same host.

---

## B8 — WiFi Disconnects After a Few Minutes

**Symptom:** ESP32-CAM connects to WiFi, works for a while, then drops WiFi and never reconnects.

**Root cause — multiple factors:**

### Factor 1: No reconnection logic
Original code had a blocking `while(WiFi.status() != WL_CONNECTED)` in `setup()` with no
timeout or retry. Once WiFi dropped, the ESP32 was stuck forever (or if it was past setup,
it simply never tried to reconnect).

### Factor 2: WiFi power management
ESP32 WiFi has a power-saving sleep mode enabled by default. During sleep, the radio turns off
briefly, which can cause packet loss and connection drops — especially bad when streaming video.

### Factor 3: WiFi mode ambiguity
Without explicitly setting `WiFi.mode(WIFI_STA)`, the ESP32 may float between AP and STA modes,
causing instability.

**Fix (in main.cpp):**
```cpp
// setup()
WiFi.mode(WIFI_STA);           // Force station-only mode
WiFi.setSleep(false);          // Disable WiFi power saving
WiFi.setAutoReconnect(true);   // Enable hardware-level auto-reconnect
WiFi.begin(ssid, password);

// loop() — check every 10 seconds
if (millis() - lastCheck > 10000) {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect();
    WiFi.begin(ssid, password);
    // Wait up to 10 seconds for reconnection...
  }
}
```

**Hardware factor:** If the buck converter supplying 5V to ESP32-CAM can't handle WiFi TX current
spikes (~310mA), the ESP32 may brown-out and reboot. Adding a **100µF electrolytic capacitor**
across the ESP32-CAM 5V/GND pins absorbs these transient spikes.

**Lesson:** Always implement WiFi reconnection logic. Never assume WiFi stays connected.
`WiFi.setSleep(false)` is critical for real-time streaming/control applications.

---

## B9 — Forward/Backward Buttons Swapped with Left/Right

**Symptom:** Pressing Forward makes the car turn, pressing Left makes the car go straight.

**Root cause:**
The motor direction truth table assumed a specific motor mounting orientation.
On the physical chassis, both Channel A motors AND Channel B motors were mounted
in the opposite orientation from what the code expected.

**How tank steering works:**
```
Forward:  Left side FORWARD  + Right side FORWARD  → straight ahead
Left:     Left side BACKWARD + Right side FORWARD  → rotates left
Right:    Left side FORWARD  + Right side BACKWARD → rotates right
Backward: Left side BACKWARD + Right side BACKWARD → straight back
```

If the motors are physically mounted "backwards" (shaft pointing the other way),
what the code thinks is "forward" becomes "backward" at the wheel level.
When both sides are reversed, "forward" (both sides code-forward = both sides physical-backward)
still goes straight — but BACKWARD. And turning commands that mix forward/backward per side
still work — but produce the OPPOSITE rotation.

**Fix:** Reversed ALL motor directions for both channels:
```cpp
void moveForward() {
  setChannel(IN1_CH, false);  // was true
  setChannel(IN2_CH, true);   // was false
  setChannel(IN3_CH, false);  // was true
  setChannel(IN4_CH, true);   // was false
  applySpeed();
}
// Same reversal applied to moveBackward, turnLeft, turnRight
```

**Lesson:** Motor direction in code depends on physical motor orientation on the chassis.
There is no "universal" forward direction — you MUST test and adjust. The simplest debug method:
run ONLY Channel A forward → observe wheel direction → adjust code to match.

---

## B10 — Touch/Mouse Double-Firing on Mobile

**Symptom:** On mobile browsers, pressing a direction button sends the command TWICE,
or the car stutters/jerks when using touch controls.

**Root cause:**
Mobile browsers fire BOTH touch events AND mouse events for backward compatibility:
```
1. touchstart fires → sends "forward"
2. touchend fires   → sends "stop"
3. mousedown fires (300ms later) → sends "forward" AGAIN
4. mouseup fires    → sends "stop" AGAIN
```
This causes a rapid forward→stop→forward→stop sequence that makes the car jerk.

Also, if a finger slides off the button, `touchend` may not fire on that button,
leaving the car stuck in the last direction.

**Fix:**
```javascript
var useTouch = false;

// Touch events (mobile)
btn.addEventListener("touchstart", function(e) {
  e.preventDefault();  // CRITICAL: prevents mouse events from firing
  useTouch = true;
  go(cmd);
}, {passive: false});

// Mouse events (desktop only)
btn.addEventListener("mousedown", function(e) {
  if (useTouch) return;  // Skip if touch device detected
  go(cmd);
});

// Safety: stop if finger slides off button
btn.addEventListener("touchcancel", function(e) {
  e.preventDefault();
  go("stop");
});

// Safety: stop if mouse leaves button area
btn.addEventListener("mouseleave", function(e) {
  if (currentCmd === cmd) go("stop");
});
```

Key elements:
- `e.preventDefault()` on touchstart blocks the subsequent mouse events
- `{passive: false}` is required because Chrome marks touch events as passive by default
- `touchcancel` handles the case where the finger slides off
- `visibilitychange` and `blur` events send stop when the user switches tabs/apps

**Lesson:** On mobile, always use `e.preventDefault()` in touch handlers to suppress
the duplicate mouse events. Use `{passive: false}` when calling `preventDefault()` in
touch handlers, otherwise Chrome will throw an error.

---

## B11 — Motor Watchdog Too Aggressive (500ms)

**Symptom:** Motors won't start at all, or start and immediately stop.
Serial Monitor shows "Watchdog: auto-stop" right after a direction command.

**Root cause:**
The motor watchdog was set to 500ms — if no command arrived within 500ms, motors auto-stop.
The web UI heartbeat sends commands every 300ms. But:

1. WiFi latency on a crowded network: 50-200ms
2. MJPEG stream consumes most of the WiFi bandwidth
3. ESP32 HTTP server processes requests sequentially per connection

So the actual time between command send (browser) and command receive (ESP32) could exceed
500ms, especially when the stream is active. The watchdog fires before the heartbeat arrives.

**Fix:** Increased watchdog timeout from 500ms to 2000ms:
```cpp
void checkMotorWatchdog() {
  if (motorsActive && (millis() - lastCommandTime > 2000)) {  // was 500
    stopMotors();
    motorsActive = false;
  }
}
```

The 2000ms timeout is safe because:
- Heartbeat sends every 300ms — at least 6 attempts before timeout
- If all 6 fail, WiFi is truly broken and stopping is correct
- 2 seconds of runaway is acceptable for a slow robot car

**Lesson:** Safety timeouts must account for real-world network latency, not ideal conditions.
Always test timeout values under load (with streaming active, not just idle).

---

## B12 — HTTP Connection Exhaustion (Buttons Stop After Minutes)

**Symptom:** Car works perfectly for 2-5 minutes, then ALL buttons stop responding.
Camera stream may also freeze. Reloading the page temporarily fixes the camera but not buttons.
Rebooting the ESP32 fixes everything until it happens again.

**Root cause — the most complex bug in this project:**

### The connection lifecycle problem:

1. The web UI heartbeat sends a new `XMLHttpRequest` every 300ms while a button is held
2. Each XHR opens a new TCP connection to the ESP32
3. HTTP/1.1 uses **keep-alive** by default — connections stay open after the response
4. The ESP32's httpd server has a default maximum of **7 open sockets**
5. After ~2 seconds of button holding, all 7 sockets are consumed by keep-alive connections
6. The server REFUSES all new connections → buttons stop working
7. Even after keep-alive connections eventually timeout (which can take 60+ seconds),
   the damage is done — pending XHRs on the browser side have already failed

### Why reloading fixes camera but not buttons:

- Camera stream (port 81) is a SEPARATE httpd instance with its own socket pool
- Reloading creates a fresh stream connection → camera works
- But port 80's socket pool is still exhausted → button commands still fail
- Only a full ESP32 reboot clears all connections

### The three-part fix:

**Part 1 — Server-side (web_server.cpp):**
```cpp
httpd_config_t config = HTTPD_DEFAULT_CONFIG();
config.max_open_sockets = 10;     // More room (was 7)
config.lru_purge_enable = true;   // Auto-close oldest connection when pool is full

// Add to cmd_handler response:
httpd_resp_set_hdr(req, "Connection", "close");  // Tell browser to close immediately
```

`lru_purge_enable = true` is the critical fix — it tells the httpd server to automatically
close the OLDEST connection when a new one arrives and the pool is full. Without this,
new connections are simply refused.

**Part 2 — Browser-side (web_ui.h JavaScript):**
```javascript
var pendingXhr = null;

function sendCmd(cmd) {
  if (pendingXhr) pendingXhr.abort();  // Cancel the previous request
  pendingXhr = new XMLHttpRequest();
  pendingXhr.timeout = 800;
  pendingXhr.open("GET", "/action?go=" + cmd, true);
  pendingXhr.send();
}
```

By aborting the previous XHR before creating a new one, only ONE connection is active
at any time. This prevents the browser from piling up connections.

**Part 3 — Heartbeat design:**
```javascript
heartbeatInterval = setInterval(function() {
  sendCmd(currentCmd);  // Reuses sendCmd which aborts previous
}, 300);
```

The heartbeat reuses `sendCmd()`, which aborts the previous request.
Combined with `Connection: close`, each heartbeat cycle:
1. Aborts the previous XHR (browser closes that TCP connection)
2. Opens a new connection
3. Sends the command
4. Server responds with `Connection: close` header
5. Browser closes the connection
→ Net result: only 1 connection open at a time.

**Lesson:** This is the most common stability bug in ESP32 web-controlled projects.
The ESP32 httpd server has very limited connection capacity. Any feature that sends
rapid HTTP requests (heartbeats, polling, sliders) MUST:
1. Reuse/abort previous connections
2. Set `Connection: close` on responses
3. Enable `lru_purge_enable` as a safety net

---

## B13 — Motors Running in Reverse (Both Channels)

**Symptom:** Forward button makes car go backward, backward makes it go forward.
Left and right also reversed. But the car DOES move — just in the wrong direction.

**Root cause:**
All four motors are physically mounted on the chassis with the shaft pointing the opposite
direction from what the code assumed. This means the "forward" rotation in code produces
"backward" wheel rotation physically. Since ALL motors are reversed, forward/backward swap
but the car still goes straight (just the wrong way). Turning also works but rotates the
wrong direction.

This is NOT the same as B9 (where forward/backward swapped with left/right). B9 was about
channels controlling the wrong motor groups. B13 is about all motors being physically reversed.

**Fix:**
Reversed the direction logic for ALL four motor functions:
```cpp
// moveForward: both channels now set to what was previously "backward"
setChannel(IN1_CH, false);  // was true
setChannel(IN2_CH, true);   // was false
setChannel(IN3_CH, false);  // was true
setChannel(IN4_CH, true);   // was false
```

The same reversal was applied to moveBackward, turnLeft, and turnRight.

**Alternative hardware fix:** Swap the two motor wires on each L298N output terminal
(swap OUT1↔OUT2 and swap OUT3↔OUT4). This reverses the physical motor direction without
changing code.

**Lesson:** There are two ways to reverse motor direction:
1. **Software:** Swap INx HIGH/LOW logic in code (easier, no tools needed)
2. **Hardware:** Swap the two motor wires on the L298N output (permanent, no code change)

Always test motor direction BEFORE writing complex control logic.
A simple test function that runs each channel independently helps identify which
motors need reversal.

---

## B14 — SD Card Fails to Mount on Programmer Board

**Symptom:** SD card initialization fails with "Mount failed" when connected to PC via MB programmer board.

**Root cause:**
The ESP32-CAM MB programmer board has a USB-to-serial chip that pulls GPIO 2 LOW through a resistor. GPIO 2 is the data line for the SD card (`SD_MMC`). The pull-down resistor prevents the SD card from communicating.

**Fix:**
Power the ESP32-CAM from an external buck converter (5V) and remove it from the MB programmer board when testing SD card functionality.

**Lesson:** The ESP32-CAM cannot use the SD card slot while plugged into the standard MB programmer board. This isn't a code issue, but a known hardware limitation.

---

## B15 — ESP32 Reboots When WiFi/Motors Start (Brownout)

**Symptom:** The ESP32-CAM randomly restarts when connecting to WiFi or when the motors start moving.

**Root cause:**
The power supply couldn't respond fast enough to transient current spikes (WiFi TX can draw >300mA instantly, motors cause voltage dips). The input voltage to the buck converter was 7V, providing only 2V of headroom for the 5V output, which was insufficient during load spikes.

**Fix:**
1. Increased the buck converter input voltage from 7V to 12V (giving 7V of headroom).
2. Lowered WiFi TX power in code (`WiFi.setTxPower(WIFI_POWER_15dBm)`) to reduce transient current spikes.

**Lesson:** The ESP32-CAM is extremely sensitive to voltage drops on the 5V rail. Always ensure adequate headroom on buck converters and add a large decoupling capacitor (100µF+) if possible.

---

## B16 — Direction Buttons Mapped Incorrectly

**Symptom:** Pressing "Left" makes the car move forward, "Forward" turns it left, and "Right" moves it backward.

**Root cause:**
The logical mapping of `IN1`-`IN4` pins to direction (forward vs. rotation) was fundamentally swapped relative to how the motors were physically wired and mounted. E.g., the code's pattern for turning left was physically driving both sides of the chassis forward.

**Fix:**
Remapped the `setChannel()` logic in `moveForward()`, `moveBackward()`, `turnLeft()`, and `turnRight()` to match the actual physical wheel responses.

**Lesson:** Wiring on DC gear motors is arbitrary. Always test one side/motor at a time to ground-truth which logical pin combinations produce straight vs rotating movements before finalizing direction logic.

---

## B17 — Erratic Motor Behavior on L298N OUT3/OUT4

**Symptom:** Motors connected to OUT3 and OUT4 of the L298N randomly get stuck or operate less efficiently than the ones on OUT1/OUT2.

**Root cause:**
DC brush motors generate significant electrical noise (EMI) that travels back down the wires and interferes with the L298N logic circuits. This can cause erratic signaling and stalling.

**Fix:**
Solder 0.1µF (100nF) ceramic capacitors directly across the two terminals of each motor. This acts as a low-pass filter, suppressing high-frequency brush noise before it reaches the driver board.

**Lesson:** EMI from brushed DC motors is a common cause of unpredictable behavior in driver modules and microcontrollers. Always decouple motors with ceramic capacitors.

---

## B18 — Angle Rotation Blocks the Web Server

**Symptom:** When clicking rotate (e.g., 90 degrees), the web UI becomes unresponsive until the car finishes turning.

**Root cause:**
The original `rotateByAngle()` function used a blocking `delay(spinTime)` to wait for the rotation to complete. Because ESP32 Arduino's `loop()` runs on the main thread alongside the HTTP server tasks, blocking it prevented the server from responding to heartbeats or MJPEG stream requests.

**Fix:**
Rewrote the rotation to be non-blocking. `rotateByAngle()` now sets a state variable (`rotationActive = true`) and calculates a `rotationEndTime = millis() + spinTime`. The `checkMotorWatchdog()` function monitors `millis()` and stops the motors once the end time is reached, allowing the ESP32 to serve HTTP requests concurrently.

**Lesson:** Never use long `delay()` calls in web server applications. Instead, use non-blocking state machines with `millis()` tracking.

---

## Quick Reference: Debugging Checklist

When something doesn't work on this project, check these in order:

| Symptom | First check |
|---------|-------------|
| PCA9685 not responding | `Wire.begin(14, 15)` — are custom pins specified? |
| Motors spin wrong direction | Swap INx HIGH/LOW in code, or swap motor wires |
| Motors don't spin at all | Are ENA/ENB jumpers REMOVED from L298N? |
| Motor whine | PWM frequency — use 100Hz, not 1000Hz |
| Camera crash on boot | Check PSRAM and frame size — QVGA without PSRAM |
| Stream URL doesn't load | Use `window.location.hostname`, check port 81 |
| WiFi drops randomly | `WiFi.setSleep(false)`, add reconnection loop |
| Buttons stop after minutes | Connection exhaustion — enable LRU purge |
| Car keeps going on its own | Watchdog timeout + heartbeat timing mismatch |
| Touch controls stutter | `e.preventDefault()` on touchstart, abort pending XHR |
| ESP32 randomly reboots | Power supply issue — check buck converter + add capacitor |
| SD Card fails to mount | Remove ESP32 from MB programmer board, use external 5V |
| Turning buttons map to forward | Remap motor channel IN pin logic combinations |
| Erratic motor spinning | Add 0.1µF capacitors to motor terminals to stop EMI |
| Video lag/low FPS | Lower resolution to QVGA, reduce ML polling frequency |
| Button response lag | Reduce heartbeat rate, limit concurrent HTTP requests |
| Cloudflare "Header too long" | Use header-stripping proxy between Cloudflare and ESP32 |
| Flashlight won't turn on | Use `gpio_reset_pin()` to steal GPIO 4 from SD_MMC |

---

## B19 — VGA Resolution Causes Stream Lag

**Symptom:** Live video stream is extremely laggy, even on the local network. Button presses also feel delayed.

**Root cause:**
The camera was set to VGA (640×480) when PSRAM was detected. At this resolution:
1. Each JPEG frame is ~30KB, saturating the ESP32's WiFi bandwidth
2. The ML pipeline had to decompress 640×480 → RGB → center-crop → downscale to 96×96 every frame
3. This processing consumed so much CPU time that the HTTP server couldn't respond to button commands in time

**Fix:**
Changed from VGA to QVGA (320×240) in `camera_setup.cpp`:
```cpp
// Before (laggy):
config.frame_size = FRAMESIZE_VGA;    // 640x480
config.jpeg_quality = 12;

// After (smooth):
config.frame_size = FRAMESIZE_QVGA;   // 320x240
config.jpeg_quality = 15;
```

This made the image 4× smaller in pixels and ~3× smaller in bytes, drastically improving both stream FPS and button responsiveness.

**Lesson:** For real-time streaming on ESP32-CAM, QVGA (320×240) is the sweet spot. The resolution is still perfectly usable for viewing and ML inference (which downscales to 96×96 anyway), while keeping bandwidth and CPU usage low enough for responsive controls.

---

## B20 — HTTP Polling Floods ESP32 (Button Lag)

**Symptom:** Buttons feel laggy — there's a noticeable delay between touching a button and the car moving.

**Root cause:**
The browser was sending heartbeat motor commands every 80ms (12/sec) AND ML detection updates every 150ms (6/sec). That's 18 HTTP requests per second hitting the ESP32's tiny web server. The server's socket pool was constantly saturated, causing new button commands to queue behind ML polling requests.

**Fix:**
1. Increased motor heartbeat interval from 80ms to 250ms (still well within 500ms watchdog)
2. Increased ML data polling from 150ms to 400ms (ML only updates every 6th frame anyway)

```javascript
// Motor heartbeat: 250ms instead of 80ms
heartbeatInterval = setInterval(function() { sendCmd(currentCmd); }, 250);

// ML overlay: 400ms instead of 150ms
setTimeout(fetchML, 400);
```

**Lesson:** On resource-constrained servers like the ESP32, every HTTP request competes for the same socket pool. Keep polling rates as low as possible while still maintaining acceptable responsiveness.

---

## B21 — Edge Impulse Library Header Rename

**Symptom:** Compilation fails with `fatal error: Object_detection_system_inferencing.h: No such file or directory` after replacing the Edge Impulse library with a retrained version.

**Root cause:**
Edge Impulse names the library's main header file based on the project name at the time of export. When the project was renamed from "Object_detection_system" to "ov2640-object_detection", the exported header changed from `Object_detection_system_inferencing.h` to `ov2640-object_detection_inferencing.h`.

**Fix:**
Updated the `#include` in `ml_pipeline.cpp`:
```cpp
// Before:
#include <Object_detection_system_inferencing.h>

// After:
#include <ov2640-object_detection_inferencing.h>
```

**Lesson:** When replacing Edge Impulse libraries, always check the actual `.h` filename inside `lib/.../src/`. The folder name doesn't matter to PlatformIO, only the header filename in the `#include` must match.

---

## B22 — Cloudflare Tunnel "Header Fields Too Long" (HTTP 431)

**Symptom:** Accessing the ESP32-CAM through a Cloudflare Quick Tunnel shows "Header fields are too long for server to interpret."

**Root cause:**
The ESP32's `esp_http_server` has a hard-coded maximum request header size of **1024 bytes** (set at compile time in the framework SDK: `CONFIG_HTTPD_MAX_REQ_HDR_LEN=1024`). This cannot be changed without recompiling the entire ESP-IDF framework.

When Cloudflare forwards a request, it injects ~400 bytes of tracking headers:
- `CF-Ray`, `CF-Connecting-IP`, `CF-Visitor`, `CF-IPCountry`
- `X-Forwarded-For`, `X-Forwarded-Proto`, `X-Forwarded-Host`
- `True-Client-IP`, `CDN-Loop`, etc.

A normal browser request is ~700 bytes. Adding Cloudflare's 400 bytes = ~1100 bytes, exceeding the 1024 limit.

**Fix:**
Created `proxy.py` — a lightweight Python HTTP proxy that runs on the same network as the ESP32. It:
1. Receives the bloated request from Cloudflare (on `localhost:8080`)
2. Strips all Cloudflare-injected headers
3. Forwards the clean ~650-byte request to the ESP32
4. Relays the ESP32's response back to Cloudflare

```
Cloudflare → proxy.py (strips CF headers) → ESP32-CAM
```

**Lesson:** Cloudflare Quick Tunnels are incompatible with bare ESP32 HTTP servers due to the hard 1024-byte header limit. A lightweight local proxy is the cleanest workaround.

---

## B23 — max_uri_handlers Overflow Crashes Server

**Symptom:** After adding a 9th HTTP endpoint (`/flashlight`), the ESP32's web server crashes or refuses all connections. Cloudflare shows "Header fields too long" but the real cause is different.

**Root cause:**
The ESP32's `HTTPD_DEFAULT_CONFIG()` sets `max_uri_handlers = 8`. When registering a 9th handler, the internal array silently overflows, corrupting adjacent memory in the server config structure. This corrupted the header size limit values, causing all requests to be rejected.

**Fix:**
Explicitly set a higher limit in `web_server.cpp`:
```cpp
httpd_config_t config = HTTPD_DEFAULT_CONFIG();
config.max_uri_handlers = 12;  // Default was 8, we now have 9 endpoints
```

**Lesson:** Always check default limits when adding new endpoints. The `max_uri_handlers` overflow is particularly dangerous because it causes silent memory corruption rather than a clear error message.

---

## B24 — GPIO 4 Flashlight Blocked by SD_MMC

**Symptom:** The flashlight toggle button in the web UI does nothing. No LED lights up.

**Root cause:**
GPIO 4 is the ESP32-CAM's built-in flash LED pin, but it's also shared with the SD card's data line (SD_MMC Data1). Even though the SD card runs in 1-bit mode (which doesn't use GPIO 4 for data), the ESP32's internal GPIO matrix locks the pin when SD_MMC initializes. The standard Arduino `pinMode()` and `digitalWrite()` functions cannot override this lock.

**Fix:**
Used low-level ESP-IDF functions to forcibly reclaim the pin:
```cpp
#define FLASH_LED_PIN GPIO_NUM_4

// Force control away from SD_MMC peripheral
gpio_reset_pin(FLASH_LED_PIN);
gpio_set_direction(FLASH_LED_PIN, GPIO_MODE_OUTPUT);
gpio_set_level(FLASH_LED_PIN, state);
```

`gpio_reset_pin()` disconnects the pin from whatever peripheral was using it, then `gpio_set_direction()` and `gpio_set_level()` take direct hardware control.

**Lesson:** When GPIO pins are shared between peripherals (SD card, camera, I2C), Arduino-level functions may not work. Use the ESP-IDF `gpio_reset_pin()` to forcibly reclaim a pin from a peripheral.

---

## B25 — Cloudflare/Proxy IPv6 vs IPv4 Mismatch

**Symptom:** Cloudflare tunnel shows `ERR: dial tcp [::1]:8080: connectex: connection refused` — proxy appears to be running but Cloudflare can't reach it.

**Root cause:**
The proxy was binding to `localhost` which resolves to `127.0.0.1` (IPv4 only). But Cloudflare's `cloudflared` on Windows tried to connect via `[::1]` (IPv6 loopback) first. Since the proxy wasn't listening on IPv6, the connection was refused.

**Fix:**
1. Changed the proxy to bind to `0.0.0.0` (all interfaces, both IPv4 and IPv6):
```python
server = http.server.HTTPServer(('0.0.0.0', PROXY_PORT), StripProxy)
```

2. Instructed the Cloudflare command to use explicit IPv4:
```cmd
cloudflared tunnel --url http://127.0.0.1:8080
```

**Lesson:** On Windows, `localhost` can resolve to either `127.0.0.1` (IPv4) or `[::1]` (IPv6). When two programs need to talk to each other on localhost, either bind to `0.0.0.0` (accept all) or use the explicit IP `127.0.0.1` in both the server and client.

---

## B26 — HTTPS Tunnel Kills Continuous MJPEG Video (Black Screen)

**Symptom:** Live stream video works perfectly via the local IP using Port 81. But over the Cloudflare HTTPS link, the video element stays completely black or loads one frame and stalls.

**Root cause:**
The ESP32 streams video using `multipart/x-mixed-replace` (MJPEG) without a `Content-Length`. This is an infinite single HTTP request. Cloudflare's tunneling edge attempts to analyze and buffer standard HTTP traffic. Because the MJPEG stream never "finishes", Cloudflare's buffer holds the chunk indefinitely or terminates the connection for taking too long, resulting in a black screen.

**Fix:**
Bypassed Cloudflare's MJPEG limitations by engineering a self-regulating "Adaptive Frame Poller" in JavaScript. Instead of using a continuous stream, the Web UI requests individual JPEG frames (`/frame`) as fast as the physical internet connection allows:

```javascript
function fetchNextFrame() {
  var img = new Image();
  img.onload = function() {
    document.getElementById("stream").src = img.src; // Show frame
    fetchNextFrame(); // Instantly ask for the next one
  };
  img.src = `/frame?t=${new Date().getTime()}`;
}
```

This prevents requests from piling up and guarantees that the Cloudflare tunnel never buffers or stalls, resulting in the absolute maximum FPS the link can provide organically.

---

## B27 — Severe Control Lag on Global Proxy

**Symptom:** When accessing the robot through the Internet Tunnel, control buttons either take full seconds to respond or fail completely (502 Timeout), despite working instantly on local Wi-Fi.

**Root cause:**
The custom header-stripping `proxy.py` was originally instantiated using Python's default `http.server.HTTPServer`. This built-in class is strictly **single-threaded**, meaning it processes exactly one HTTP request at a time. Every time the Web UI requested a video frame or queried the ML pipeline, the proxy was busy. If you pressed "Forward", that API call had to wait in a queue until the video frame finished downloading over the slow cellular internet link. 

**Fix:**
Replaced the base server with `ThreadingHTTPServer`. This forces the proxy to spawn a new, non-blocking Thread for every incoming connection.
```python
from http.server import ThreadingHTTPServer

# ThreadingHTTPServer ensures infinite parallel connections
server = ThreadingHTTPServer(('0.0.0.0', PROXY_PORT), StripProxy)
```

Now, the proxy can download a massive video frame on Thread A while instantly triggering your motor controls on Thread B. The response time over the internet became completely seamless.

---

## Quick Reference: Debugging Checklist

When something doesn't work on this project, check these in order:

| Symptom | First check |
|---------|-------------|
| PCA9685 not responding | `Wire.begin(14, 15)` — are custom pins specified? |
| Motors spin wrong direction | Swap INx HIGH/LOW in code, or swap motor wires |
| Motors don't spin at all | Are ENA/ENB jumpers REMOVED from L298N? |
| Motor whine | PWM frequency — use 100Hz, not 1000Hz |
| Camera crash on boot | Check PSRAM and frame size — QVGA without PSRAM |
| Stream URL doesn't load | Use `window.location.hostname`, check port 81 |
| WiFi drops randomly | `WiFi.setSleep(false)`, add reconnection loop |
| Buttons stop after minutes | Connection exhaustion — enable LRU purge |
| Car keeps going on its own | Watchdog timeout + heartbeat timing mismatch |
| Touch controls stutter | `e.preventDefault()` on touchstart, abort pending XHR |
| ESP32 randomly reboots | Power supply issue — check buck converter + add capacitor |
| SD Card fails to mount | Remove ESP32 from MB programmer board, use external 5V |
| Turning buttons map to forward | Remap motor channel IN pin logic combinations |
| Erratic motor spinning | Add 0.1µF capacitors to motor terminals to stop EMI |
| Video lag/low FPS | Lower resolution to QVGA, reduce ML polling frequency |
| Button response lag | Reduce heartbeat rate, limit concurrent HTTP requests |
| Cloudflare "Header too long" | Use header-stripping proxy between Cloudflare and ESP32 |
| Flashlight won't turn on | Use `gpio_reset_pin()` to steal GPIO 4 from SD_MMC |
| Cloudflare 502 errors | Ensure proxy and ESP32 are on the same WiFi network |
| Tunnel "context canceled" | Reduce frame polling rate for HTTPS mode (500ms+) |

// End of Debug Log