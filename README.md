# 🤖 RoboView: ESP32-CAM AI Surveillance Rover

A fully teleoperated 4-wheel-drive robotics platform built around the ESP32-CAM. This embedded systems project transforms a simple microcontroller into a global surveillance rover capable of live video streaming, precision motor control, SD card photo capture, hardware flashlight control, and on-device machine learning (TinyML)—all accessible from anywhere in the world through a secure web dashboard.

---

## 🎯 Functional Capabilities

All features are tightly integrated and instantly accessible via an asynchronous, mobile-friendly Web UI served directly from the embedded device:

*   **Live Target Identification (TinyML):** This robo is trained on the grounds of tiny-ML using edge-impulse platform to detect and identify the objects in the frame with the percentage depicting the confidence score of the detection.
*   **High-Throughput Video Streaming:** Streams real-time MJPEG video using a dedicated HTTP socket for zero-lag remote driving.
*   **SD Card Local Storage:** Captures high-resolution JPEG photographs on command and writes them directly to the onboard micro-SD card over the SD_MMC 1-bit bus.
*   **Precision Angle Rotation:** Allows operators to input specific degree values (e.g., 45°, 90°, 180°). The firmware calculates temporal rotational offsets to spin the chassis to exact angles using non-blocking state machines.
*   **Dynamic Speed Modulation:** Offers granular speed adjustments for the DC motors, ranging from slow, stealthy crawling to maximum differential thrust.
*   **Night Mode (Flashlight Override):** Directly toggles the ESP32-CAM's high-intensity onboard LED for illumination and surveillance in unlit environments.

---

## ⚙️ Embedded Architecture Constraints & Solutions

### Hardware & Kinematics
- **4WD Tank Steering:** Employs a dual H-bridge L298N driver to control four independent DC gear motors. The firmware computes differential thrust for smooth, variable-speed tank-style rotation and linear movement.
- **I2C PWM Expansion:** Overcomes the severe GPIO constraints of the ESP32-CAM by offloading motor control signaling to a PCA9685 16-channel PWM controller via the I2C bus (operating at 100Hz to prevent audible motor coil whine).
- **Power Architecture:** Utilizes a dedicated 12V-to-5V buck converter to provide stable logic-level voltage to the ESP32, completely isolated from motor spikes. 100nF ceramic capacitors are integrated across motor terminals to suppress back-EMF and high-frequency brush noise.

### Firmware & Processing
- **Memory & Resource Management:** Intelligently allocates the 4MB PSRAM for double-buffered QVGA (320x240) JPEG compression, balancing ML tensor processing with real-time video streaming across the limited Wi-Fi bandwidth.
- **Hardware-Level GPIO Override:** Bypasses standard Arduino Core limitations using ESP-IDF low-level macros (`gpio_reset_pin`) to forcibly reclaim GPIO 4 from the SD_MMC peripheral. This allows the high-power flashlight to function *while* the SD card is initialized.

### Telemetry & Network Routing
- **Asynchronous HTTP Server:** Runs a multi-threaded ESP-IDF `httpd` web server. Port 81 is dedicated exclusively to bare-metal MJPEG streaming, while Port 80 handles concurrent REST API commands for motor telemetry, camera snapshots, and ML JSON payloads.
- **Header-Stripping Proxy (Cloudflare Integration):** Solves the ESP32's hardcoded 1024-byte HTTP header ceiling. A custom local Python proxy automatically scans the subnet, intercepts bulky cellular/Cloudflare tracked requests, strips excess headers, and routes a clean payload via the local loopback, granting global control without NAT manipulation.

---

## 🛠️ Hardware Bill of Materials (BOM)

*   **MCU:** ESP32-CAM (AI-Thinker module + OV2640 Camera + 4MB PSRAM + MicroSD Slot)
*   **Motor Control:** L298N Dual H-Bridge Module
*   **IO Expansion:** PCA9685 16-Channel 12-bit PWM I2C Controller
*   **Actuators:** 4x DC Gear Motors (Typical 3V-6V yellow motors)
*   **Chassis:** Standard 4-Wheel Drive acrylic/aluminum robotic chassis
*   **Power Supply:** 12V Li-Ion / NiMH Battery Pack
*   **Power Regulation:** LM2596 (or similar) DC-DC Buck Converter (Set strictly to 5.0V output)
*   **Passives:** 4x 100nF Ceramic Capacitors (EMI filtering)

---

## 🔧 Wiring Topology

1.  **I2C Bus:** 
    *   ESP32-CAM `GPIO 14` (SDA) -> PCA9685 `SDA`
    *   ESP32-CAM `GPIO 15` (SCL) -> PCA9685 `SCL`
2.  **Motor Driver Logic:** 
    *   PCA9685 PWM Channels `0-5` -> L298N `ENA`, `IN1`, `IN2`, `IN3`, `IN4`, `ENB`
3.  **Power Distribution:** 
    *   Buck Converter 5V OUT -> ESP32-CAM `5V` pin, PCA9685 `VCC`, L298N `5V` Logic pin.
    *   Battery 12V OUT -> L298N `12V` Input.
    *   **CRITICAL:** Ensure all components share a common Ground (GND).

---

## 🚀 Flashing & Quick Start

1.  Clone this repository.
2.  Open the project in **VS Code** with the **PlatformIO** extension.
3.  Navigate to `src/main.cpp` and inject your network credentials:
    ```cpp
    const char *ssid = "YOUR_WIFI_SSID";
    const char *password = "YOUR_WIFI_PASSWORD";
    ```
4.  Connect your ESP32-CAM via an FTDI adapter (Remember to pull `GPIO 0` to `GND` during boot to enter flash mode).
5.  Click PlatformIO's **Build** and **Upload**.
6.  Open the Serial Monitor (115200 baud) to retrieve the dynamically assigned local IP address.

---

## 🌍 Cellular / Global Routing Override

To teleoperate the rover outside of the local subnet (e.g., via 4G/5G cellular):

1.  Ensure the ESP32-CAM and a host machine are on the same local subnet.
2.  Install `cloudflared` on the host machine.
3.  Execute `start_global.bat` located in the root repository.
4.  The script will initialize the local proxy to bypass ESP32 header limitations and output a secure HTTPS Cloudflare tunnel link for remote operation.

---

## 🐞 Bugs, Limitations, & Debug Log

Developing complex edge-AI and real-time streaming applications on the highly constrained ESP32-CAM architecture presents numerous challenges (socket exhaustion, PSRAM crashes, EMI interference). 

Please consult the comprehensive [**DEBUG_LOG.md**](DEBUG_LOG.md) to review complete root-cause analyses and code-level fixes for every major hardware and software bug encountered during development.
