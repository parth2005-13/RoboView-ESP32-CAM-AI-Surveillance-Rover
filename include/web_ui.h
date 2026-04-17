// web_ui.h

#ifndef WEB_UI_H
#define WEB_UI_H

#include <Arduino.h>

static const char PROGMEM INDEX_HTML[] = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>4WD ESP32-CAM Robot</title>
  <meta name="viewport" content="width=device-width, initial-scale=1, user-scalable=no">
  <style>
    :root {
      --bg: #0b0e17;
      --card: rgba(20, 27, 45, 0.85);
      --accent: #00d4ff;
      --accent2: #7b2ff7;
      --danger: #ff4757;
      --gold: #ffa502;
      --green: #2ed573;
      --glass: rgba(255,255,255,0.05);
      --border: rgba(0,212,255,0.15);
      --text: #e8ecf1;
      --muted: #6b7a99;
      --radius: 16px;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', system-ui, sans-serif;
      background: var(--bg);
      color: var(--text);
      min-height: 100vh;
      overflow-x: hidden;
      -webkit-user-select: none; user-select: none;
    }

    /* Top Bar */
    .topbar {
      display: flex; align-items: center; justify-content: space-between;
      padding: 12px 16px;
      background: linear-gradient(135deg, rgba(123,47,247,0.15), rgba(0,212,255,0.1));
      border-bottom: 1px solid var(--border);
      backdrop-filter: blur(20px); -webkit-backdrop-filter: blur(20px);
    }
    .topbar h1 {
      font-size: 1.1rem; font-weight: 700;
      background: linear-gradient(135deg, var(--accent), var(--accent2));
      -webkit-background-clip: text; -webkit-text-fill-color: transparent;
      letter-spacing: 1px;
    }
    .hamburger {
      width: 36px; height: 36px; background: var(--glass);
      border: 1px solid var(--border); border-radius: 10px;
      display: flex; flex-direction: column; align-items: center;
      justify-content: center; gap: 4px; cursor: pointer;
      transition: all 0.3s;
    }
    .hamburger:active { background: var(--accent); }
    .hamburger span {
      display: block; width: 18px; height: 2px;
      background: var(--text); border-radius: 1px;
      transition: all 0.3s;
    }
    .hamburger.open span:nth-child(1) { transform: rotate(45deg) translate(4px,4px); }
    .hamburger.open span:nth-child(2) { opacity: 0; }
    .hamburger.open span:nth-child(3) { transform: rotate(-45deg) translate(4px,-4px); }

    /* Main Content */
    .main { padding: 12px; max-width: 520px; margin: 0 auto; }

    /* Stream */
    .stream-wrap {
      position: relative; border-radius: var(--radius); overflow: hidden;
      border: 1px solid var(--border); margin-bottom: 14px;
      box-shadow: 0 8px 32px rgba(0,212,255,0.08);
    }
    .stream-wrap img { width: 100%; display: block; background: #000; min-height: 180px; }
    #mlCanvas {
      position: absolute; top: 0; left: 0; width: 100%; height: 100%; 
      pointer-events: none; z-index: 10;
    }
    .stream-badge {
      position: absolute; top: 10px; left: 10px;
      background: rgba(255,71,87,0.9); color: #fff;
      font-size: 0.65rem; font-weight: 700; padding: 3px 8px;
      border-radius: 6px; letter-spacing: 1px;
    }
    #statusBadge {
      position: absolute; bottom: 10px; right: 10px;
      background: rgba(0,0,0,0.6); color: var(--accent);
      font-size: 0.7rem; font-weight: 600; padding: 4px 10px;
      border-radius: 8px; backdrop-filter: blur(8px);
    }

    /* Speed */
    .speed-bar {
      display: flex; align-items: center; gap: 10px;
      background: var(--card); border: 1px solid var(--border);
      border-radius: 12px; padding: 10px 14px; margin-bottom: 14px;
      backdrop-filter: blur(12px);
    }
    .speed-bar label { font-size: 0.7rem; color: var(--muted); text-transform: uppercase; letter-spacing: 1px; }
    .speed-bar input[type=range] {
      flex: 1; -webkit-appearance: none; height: 6px;
      border-radius: 3px; outline: none;
      background: linear-gradient(90deg, var(--accent2), var(--accent));
      opacity: 0.4;
    }
    .speed-bar input[type=range]::-webkit-slider-thumb {
      -webkit-appearance: none; width: 20px; height: 20px;
      border-radius: 50%; background: var(--accent);
      box-shadow: 0 0 10px rgba(0,212,255,0.5); cursor: pointer;
    }
    .speed-val { font-size: 1.1rem; font-weight: 700; color: var(--accent); min-width: 42px; text-align: right; }

    /* D-Pad */
    .dpad {
      display: grid; grid-template-columns: repeat(3, 1fr);
      gap: 8px; max-width: 280px; margin: 0 auto 14px;
    }
    .dpad .spacer { visibility: hidden; }
    .d-btn {
      aspect-ratio: 1; border-radius: 14px;
      border: 1px solid var(--border);
      background: var(--card);
      backdrop-filter: blur(12px);
      color: var(--text); font-size: 1.4rem;
      display: flex; flex-direction: column;
      align-items: center; justify-content: center;
      gap: 2px; cursor: pointer;
      transition: all 0.15s; touch-action: none;
      -webkit-tap-highlight-color: transparent;
    }
    .d-btn span { font-size: 0.55rem; text-transform: uppercase; letter-spacing: 1px; color: var(--muted); }
    .d-btn:active, .d-btn.active {
      background: linear-gradient(135deg, var(--accent), var(--accent2));
      border-color: var(--accent); color: #fff;
      box-shadow: 0 0 20px rgba(0,212,255,0.3);
      transform: scale(0.95);
    }
    .d-btn:active span, .d-btn.active span { color: rgba(255,255,255,0.8); }
    .d-btn.stop-btn {
      background: rgba(255,71,87,0.15);
      border-color: rgba(255,71,87,0.3); color: var(--danger);
    }
    .d-btn.stop-btn:active, .d-btn.stop-btn.active {
      background: var(--danger); color: #fff;
      box-shadow: 0 0 20px rgba(255,71,87,0.4);
    }

    /* Sidebar */
    .overlay {
      position: fixed; inset: 0; background: rgba(0,0,0,0.5);
      z-index: 90; opacity: 0; pointer-events: none;
      transition: opacity 0.3s;
    }
    .overlay.show { opacity: 1; pointer-events: auto; }
    .sidebar {
      position: fixed; top: 0; right: -320px; width: 300px; height: 100%;
      background: linear-gradient(180deg, #0f1525, #0b0e17);
      border-left: 1px solid var(--border);
      z-index: 100; padding: 60px 16px 16px;
      overflow-y: auto; transition: right 0.3s cubic-bezier(0.4, 0, 0.2, 1);
    }
    .sidebar.open { right: 0; }
    .sb-title {
      font-size: 0.7rem; color: var(--muted); text-transform: uppercase;
      letter-spacing: 2px; margin: 16px 0 8px; padding-bottom: 6px;
      border-bottom: 1px solid var(--border);
    }
    .sb-title:first-child { margin-top: 0; }

    /* Angle Buttons */
    .angle-row { display: flex; gap: 6px; margin-bottom: 6px; }
    .angle-row-header { font-size: 0.65rem; color: var(--muted); margin: 4px 0; }
    .a-btn {
      flex: 1; padding: 10px 4px; border-radius: 10px;
      border: 1px solid rgba(255,165,2,0.3);
      background: rgba(255,165,2,0.08); color: var(--gold);
      font-size: 0.8rem; font-weight: 700; cursor: pointer;
      text-align: center; transition: all 0.15s;
    }
    .a-btn:active { background: var(--gold); color: var(--bg); }
    .a-btn.right { border-color: rgba(46,213,115,0.3); background: rgba(46,213,115,0.08); color: var(--green); }
    .a-btn.right:active { background: var(--green); color: var(--bg); }

    /* Cal slider */
    .cal-row {
      display: flex; align-items: center; gap: 8px;
      margin: 8px 0; padding: 8px; border-radius: 10px;
      background: var(--glass); border: 1px solid var(--border);
    }
    .cal-row input[type=range] {
      flex: 1; -webkit-appearance: none; height: 4px;
      border-radius: 2px; background: rgba(255,165,2,0.3); outline: none;
    }
    .cal-row input[type=range]::-webkit-slider-thumb {
      -webkit-appearance: none; width: 16px; height: 16px;
      border-radius: 50%; background: var(--gold); cursor: pointer;
    }
    .cal-val { font-size: 0.8rem; font-weight: 700; color: var(--gold); min-width: 50px; text-align: right; }

    /* Capture */
    .capture-btn {
      width: 100%; padding: 12px; border-radius: 12px; border: none;
      background: linear-gradient(135deg, var(--danger), #ff6b81);
      color: #fff; font-size: 0.9rem; font-weight: 700;
      cursor: pointer; margin: 8px 0; transition: all 0.15s;
    }
    .capture-btn:active { transform: scale(0.97); }
    .capture-btn:disabled { opacity: 0.4; cursor: default; }
    #captureStatus { font-size: 0.7rem; color: var(--muted); margin: 4px 0 8px; }

    /* Gallery */
    .gallery { display: grid; grid-template-columns: repeat(3, 1fr); gap: 6px; margin: 8px 0; }
    .gallery img {
      width: 100%; height: 60px; object-fit: cover;
      border-radius: 8px; border: 1px solid var(--border); cursor: pointer;
    }
    .gallery img:hover { border-color: var(--accent); }
    .gallery-empty { grid-column: 1/-1; text-align: center; color: var(--muted); font-size: 0.75rem; padding: 12px; }
    .sb-actions { display: flex; gap: 6px; }
    .sb-btn {
      flex: 1; padding: 8px; border-radius: 8px; font-size: 0.7rem;
      border: 1px solid var(--border); background: var(--glass);
      color: var(--muted); cursor: pointer; text-align: center;
    }
    .sb-btn:active { background: var(--accent); color: var(--bg); }
    .sb-btn.danger { border-color: rgba(255,71,87,0.3); color: var(--danger); }
    .sb-btn.danger:active { background: var(--danger); color: #fff; }

    /* Modal */
    .modal {
      display: none; position: fixed; inset: 0;
      background: rgba(0,0,0,0.92); z-index: 200;
      justify-content: center; align-items: center; flex-direction: column;
    }
    .modal.open { display: flex; }
    .modal img { max-width: 95%; max-height: 75%; border-radius: 12px; }
    .modal-close {
      position: absolute; top: 14px; right: 14px;
      background: none; border: 1px solid var(--text); color: var(--text);
      width: 36px; height: 36px; border-radius: 10px;
      font-size: 1.2rem; cursor: pointer; display: flex;
      align-items: center; justify-content: center;
    }
    .modal-dl {
      margin-top: 14px; background: var(--accent); color: var(--bg);
      border: none; padding: 10px 28px; border-radius: 10px;
      font-weight: 700; cursor: pointer; text-decoration: none;
    }
  </style>
</head>
<body>

  <!-- Top Bar -->
  <div class="topbar">
    <h1>&#x1F697; ROBOVIEW</h1>
    <div style="display: flex; gap: 16px; align-items: center;">
      <div id="flashBtn" onclick="toggleFlash()" style="font-size: 1.3rem; cursor: pointer; color: var(--muted); transition: 0.3s;" title="Toggle Flashlight">&#x1F526;</div>
      <div class="hamburger" id="menuBtn" onclick="toggleSidebar()">
        <span></span><span></span><span></span>
      </div>
    </div>
  </div>

  <!-- Main Content -->
  <div class="main">
    <div class="stream-wrap">
      <img id="stream" src="">
      <canvas id="mlCanvas"></canvas>
      <div class="stream-badge">&#x25CF; LIVE</div>
      <div id="statusBadge">Stopped</div>
    </div>

    <div class="speed-bar">
      <label>Speed</label>
      <input type="range" id="speedSlider" min="0" max="100" value="70" oninput="updateSpeed(this.value)">
      <div class="speed-val" id="speedVal">70%</div>
    </div>

    <div class="dpad">
      <div class="spacer"></div>
      <div class="d-btn" data-cmd="forward">&#x25B2;<span>FWD</span></div>
      <div class="spacer"></div>
      <div class="d-btn" data-cmd="left">&#x25C0;<span>LEFT</span></div>
      <div class="d-btn stop-btn" data-cmd="stop">&#x23F9;<span>STOP</span></div>
      <div class="d-btn" data-cmd="right">&#x25B6;<span>RIGHT</span></div>
      <div class="spacer"></div>
      <div class="d-btn" data-cmd="backward">&#x25BC;<span>REV</span></div>
      <div class="spacer"></div>
    </div>
  </div>

  <!-- Overlay -->
  <div class="overlay" id="overlay" onclick="toggleSidebar()"></div>

  <!-- Sidebar -->
  <div class="sidebar" id="sidebar">
    <div class="sb-title">&#x1F504; Angle Rotation</div>
    <div class="angle-row-header">&#x21BA; Rotate Left</div>
    <div class="angle-row">
      <div class="a-btn" onclick="rotate(-60)">60&deg;</div>
      <div class="a-btn" onclick="rotate(-90)">90&deg;</div>
      <div class="a-btn" onclick="rotate(-180)">180&deg;</div>
      <div class="a-btn" onclick="rotate(-360)">360&deg;</div>
    </div>
    <div class="angle-row-header">&#x21BB; Rotate Right</div>
    <div class="angle-row">
      <div class="a-btn right" onclick="rotate(60)">60&deg;</div>
      <div class="a-btn right" onclick="rotate(90)">90&deg;</div>
      <div class="a-btn right" onclick="rotate(180)">180&deg;</div>
      <div class="a-btn right" onclick="rotate(360)">360&deg;</div>
    </div>
    <div class="cal-row">
      <span style="font-size:0.65rem;color:var(--muted)">CAL</span>
      <input type="range" id="calSlider" min="500" max="6000" value="2000" step="100" oninput="updateCal(this.value)">
      <div class="cal-val" id="calVal">2000ms</div>
    </div>

    <div class="sb-title">&#x1F4F7; Photo Capture</div>
    <button class="capture-btn" id="captureBtn" onclick="capturePhoto()">&#x1F4F8; Capture to SD</button>
    <div id="captureStatus">Ready</div>
    <div class="gallery" id="gallery"><div class="gallery-empty">No photos yet</div></div>
    <div class="sb-actions">
      <div class="sb-btn" onclick="loadGallery()">&#x1F504; Refresh</div>
      <div class="sb-btn danger" onclick="deletePhotos()">&#x1F5D1; Delete All</div>
    </div>
  </div>

  <!-- Photo Modal -->
  <div class="modal" id="photoModal">
    <button class="modal-close" onclick="closeModal()">&times;</button>
    <img id="modalImg" src="">
    <a class="modal-dl" id="modalDownload" href="" download>&#x2B07; Download</a>
  </div>

  <script>
    /* Stream & ML Overlay */
    var mlCanvas, mlCtx;
    function fetchNextFrame() {
      // Create an invisible image to load the frame fully before displaying it
      var img = new Image();
      img.onload = function() {
        document.getElementById("stream").src = img.src; // Update visible image
        fetchNextFrame(); // Instantly fetch the next frame (Adaptive speed)
      };
      img.onerror = function() {
        setTimeout(fetchNextFrame, 500); // Wait 500ms on error before retrying
      };
      img.src = `/frame?t=${new Date().getTime()}`;
    }
    
    window.onload = function() {
      if (window.location.protocol === 'https:' || window.location.hostname.includes('cloudflare')) {
        // Global Tunnel Mode: Use lightning-fast adaptive JPEG streaming
        fetchNextFrame();
      } else {
        // Local WiFi mode: use high-speed MJPEG stream on port 81
        document.getElementById("stream").src =
          window.location.protocol + "//" + window.location.hostname + ":81/stream";
      }
        
      mlCanvas = document.getElementById("mlCanvas");
      mlCtx = mlCanvas.getContext("2d");
      setTimeout(fetchML, 1000);
    };

    function fetchML() {
      var xhr = new XMLHttpRequest();
      xhr.timeout = 200; // Fast timeout so we don't pile up requests
      xhr.open("GET", "/ml_data", true);
      xhr.onload = function() {
        if(xhr.status === 200) {
          try { drawML(JSON.parse(xhr.responseText)); } catch(e) {}
        }
        setTimeout(fetchML, 400); // 400ms is perfectly smooth for 2-3 FPS ML
      };
      xhr.onerror = function() { setTimeout(fetchML, 800); };
      xhr.ontimeout = function() { setTimeout(fetchML, 400); };
      xhr.send();
    }
    
    function drawML(detections) {
      if (!mlCanvas || !mlCtx) return;
      var img = document.getElementById("stream");
      // Match canvas internal resolution to the actual displayed size of the image
      mlCanvas.width = img.clientWidth;
      mlCanvas.height = img.clientHeight;
      mlCtx.clearRect(0, 0, mlCanvas.width, mlCanvas.height);
      
      if (!detections || !detections.length) return;
      
      // The C++ AI only looks at the perfectly square center crop of the image!
      var min_dim = Math.min(mlCanvas.width, mlCanvas.height);
      var offsetX = (mlCanvas.width - min_dim) / 2.0;
      var offsetY = (mlCanvas.height - min_dim) / 2.0;
      
      // The FOMO model outputs coordinates on a 96x96 grid matching that square crop
      var scale = min_dim / 96.0;
      
      detections.forEach(function(d) {
        // Map 96x96 relative coordinates back onto the full screen overlay
        var cx = offsetX + (d.x * scale);
        var cy = offsetY + (d.y * scale);
        
        // Draw crosshair/circle
        mlCtx.beginPath();
        mlCtx.arc(cx, cy, 10, 0, 2 * Math.PI);
        mlCtx.lineWidth = 3;
        mlCtx.strokeStyle = "#4cd137";
        mlCtx.stroke();
        
        mlCtx.fillStyle = "rgba(76, 209, 55, 0.4)";
        mlCtx.fill();
        
        // Draw Label
        mlCtx.fillStyle = "#fff";
        mlCtx.font = "bold 14px sans-serif";
        mlCtx.shadowColor = "black";
        mlCtx.shadowBlur = 4;
        mlCtx.lineWidth = 1;
        var txt = d.label + " (" + Math.round(d.conf * 100) + "%)";
        mlCtx.fillText(txt, cx + 14, cy + 5);
        mlCtx.shadowBlur = 0; // reset
      });
    }

    /* Sidebar & Flashlight */
    var flashState = 0;
    function toggleFlash() {
      flashState = flashState ? 0 : 1;
      document.getElementById("flashBtn").style.color = flashState ? "var(--gold)" : "var(--muted)";
      var x = new XMLHttpRequest();
      x.open("GET", "/flashlight?v=" + flashState, true);
      x.send();
    }

    var galleryLoaded = false;
    function toggleSidebar() {
      var open = document.getElementById("sidebar").classList.toggle("open");
      document.getElementById("overlay").classList.toggle("show");
      document.getElementById("menuBtn").classList.toggle("open");
      if (open && !galleryLoaded) { loadGallery(); galleryLoaded = true; }
    }

    /* Motor Commands */
    var currentCmd = "stop", heartbeatInterval = null, pendingXhr = null;

    function sendCmd(cmd) {
      if (pendingXhr) { pendingXhr.abort(); pendingXhr = null; }
      pendingXhr = new XMLHttpRequest();
      pendingXhr.timeout = 400; // Reduced from 800ms for snappier response
      pendingXhr.open("GET", "/action?go=" + cmd, true);
      pendingXhr.send();
    }

    function go(cmd) {
      if (cmd === currentCmd) return;
      currentCmd = cmd;
      sendCmd(cmd);
      document.getElementById("statusBadge").innerText =
        cmd.charAt(0).toUpperCase() + cmd.slice(1);
      clearInterval(heartbeatInterval);
      if (cmd !== "stop") {
        // Heartbeat every 250ms (well within the 500ms watchdog) without flooding the Wi-Fi
        heartbeatInterval = setInterval(function() { sendCmd(currentCmd); }, 250);
      }
    }

    /* Angle Rotation */
    var rotating = false;
    function rotate(deg) {
      if (rotating) return;
      rotating = true;
      var dir = deg > 0 ? "Right" : "Left";
      document.getElementById("statusBadge").innerText =
        "Rotating " + dir + " " + Math.abs(deg) + "\u00B0";
      var xhr = new XMLHttpRequest();
      xhr.timeout = 15000;
      xhr.open("GET", "/action?go=rotate&val=" + deg, true);
      xhr.onloadend = function() {
        rotating = false;
        document.getElementById("statusBadge").innerText = "Stopped";
      };
      xhr.send();
    }
    function updateCal(v) {
      document.getElementById("calVal").innerText = v + "ms";
      var x = new XMLHttpRequest(); x.open("GET", "/action?go=calibrate&val=" + v, true); x.send();
    }

    /* Photo Capture */
    var capturing = false;
    function capturePhoto() {
      if (capturing) return;
      capturing = true;
      var btn = document.getElementById("captureBtn");
      btn.disabled = true; btn.innerText = "\u23F3 Saving...";
      document.getElementById("captureStatus").innerText = "Saving to SD (motors paused)...";
      var xhr = new XMLHttpRequest();
      xhr.timeout = 10000;
      xhr.open("GET", "/capture", true);
      xhr.onload = function() {
        try {
          var r = JSON.parse(xhr.responseText);
          document.getElementById("captureStatus").innerText =
            r.ok ? "Saved! (" + r.count + " on SD)" : "Error: " + (r.error || "Unknown");
          if (r.ok) loadGallery();
        } catch(e) { document.getElementById("captureStatus").innerText = "Error"; }
        btn.disabled = false; btn.innerText = "\uD83D\uDCF8 Capture to SD"; capturing = false;
      };
      xhr.onerror = function() {
        document.getElementById("captureStatus").innerText = "Network error";
        btn.disabled = false; btn.innerText = "\uD83D\uDCF8 Capture to SD"; capturing = false;
      };
      xhr.ontimeout = function() {
        document.getElementById("captureStatus").innerText = "Timeout";
        btn.disabled = false; btn.innerText = "\uD83D\uDCF8 Capture to SD"; capturing = false;
      };
      xhr.send();
    }

    function loadGallery() {
      var xhr = new XMLHttpRequest();
      xhr.timeout = 10000;
      xhr.open("GET", "/photos", true);
      xhr.onload = function() {
        try {
          var photos = JSON.parse(xhr.responseText);
          var g = document.getElementById("gallery");
          g.innerHTML = "";
          if (!photos.length) { g.innerHTML = "<div class='gallery-empty'>No photos yet</div>"; return; }
          photos.forEach(function(p) {
            var num = p.name.replace("photo_","").replace(".jpg","");
            var img = document.createElement("img");
            img.src = "/photo?n=" + parseInt(num);
            img.loading = "lazy";
            img.onclick = function() { openModal(parseInt(num)); };
            g.appendChild(img);
          });
        } catch(e) { document.getElementById("gallery").innerHTML = "<div class='gallery-empty'>Load error</div>"; }
      };
      xhr.send();
    }
    function openModal(n) {
      document.getElementById("modalImg").src = "/photo?n=" + n;
      var dl = document.getElementById("modalDownload");
      dl.href = "/photo?n=" + n; dl.download = "photo_" + n + ".jpg";
      document.getElementById("photoModal").classList.add("open");
    }
    function closeModal() {
      document.getElementById("photoModal").classList.remove("open");
    }
    function deletePhotos() {
      if (!confirm("Delete ALL photos from SD?")) return;
      var x = new XMLHttpRequest(); x.open("GET", "/delete_photos", true);
      x.onload = function() { document.getElementById("captureStatus").innerText = "Deleted"; loadGallery(); };
      x.send();
    }

    /* Touch/Mouse D-Pad */
    var useTouch = false;
    document.querySelectorAll(".d-btn[data-cmd]").forEach(function(btn) {
      var cmd = btn.getAttribute("data-cmd");
      btn.addEventListener("touchstart", function(e) {
        e.preventDefault(); useTouch = true; btn.classList.add("active");
        cmd === "stop" ? go("stop") : go(cmd);
      }, {passive: false});
      btn.addEventListener("touchend", function(e) {
        e.preventDefault(); btn.classList.remove("active");
        if (cmd !== "stop") go("stop");
      }, {passive: false});
      btn.addEventListener("touchcancel", function(e) {
        e.preventDefault(); btn.classList.remove("active");
        if (cmd !== "stop") go("stop");
      }, {passive: false});
      btn.addEventListener("mousedown", function(e) {
        if (useTouch) return; e.preventDefault(); btn.classList.add("active");
        cmd === "stop" ? go("stop") : go(cmd);
      });
      btn.addEventListener("mouseup", function(e) {
        if (useTouch) return; e.preventDefault(); btn.classList.remove("active");
        if (cmd !== "stop") go("stop");
      });
      btn.addEventListener("mouseleave", function(e) {
        if (useTouch) return; btn.classList.remove("active");
        if (currentCmd === cmd && cmd !== "stop") go("stop");
      });
    });
    document.addEventListener("visibilitychange", function() { if (document.hidden) go("stop"); });
    window.addEventListener("blur", function() { go("stop"); });

    /* Speed */
    var spdT = null;
    function updateSpeed(v) {
      document.getElementById("speedVal").innerText = v + "%";
      clearTimeout(spdT);
      spdT = setTimeout(function() {
        var x = new XMLHttpRequest(); x.open("GET", "/action?go=speed&val=" + v, true); x.send();
      }, 200);
    }
  </script>
</body>
</html>
)rawliteral";

#endif // WEB_UI_H
