# Varun Sharma — Lab Notebook

---

## Entry 1 — March 4, 2026
**Commit:** `48f27c01` — esp32 initial test

**Objective:** Initial ESP32-S3 bringup and development environment setup.

**Record:** Set up PlatformIO project for the ESP32-S3-WROOM-1 on the devkit board. Configured platformio.ini with espressif32 platform, esp32-s3-devkitc-1 board, and Arduino framework. Compiled and uploaded a basic serial test program over USB. Confirmed serial monitor output at 115200 baud. This establishes the baseline development workflow — all future firmware builds on this project structure.

---

## Entry 2 — March 5, 2026
**Commit:** `f8a09422` — pi+control+gyro

**Objective:** Bring up Pi-to-ESP32 UART communication and initial IMU testing.

**Record:** Wrote initial UART bridge between the Raspberry Pi and ESP32. Configured Pi serial on /dev/ttyS0 at 115200 baud, ESP32 UART2 on GPIO17 (TX) and GPIO18 (RX). Tested bidirectional ASCII string transmission. Began initial gyroscope/IMU reads over SPI on the ESP32 using the SparkFun LSM6DSO library. Confirmed SPI bus initializes but WHO_AM_I read not yet validated on final hardware. Also started structuring the control code — separate files for IMU, PID, Comms, Encoder modules.

---

## Entry 3 — March 31, 2026
**Commits:** `d08fb65c` — new changes, `e7b6c4d3` — changes to IMU

**Objective:** IMU driver development and complementary filter implementation.

**Record:** Developed the full IMU.cpp driver for the LSM6DSO over SPI. Configured SPI with CS=21, MOSI=18, SCK=14, MISO=13 matching the PCB layout. Implemented complementary filter for roll/pitch estimation (alpha=0.98) with gyro low-pass filtering (coefficient=0.85). Added axis remapping to match the robot's physical orientation — camera faces +x, so accelerometer and gyro axes are swapped accordingly. Added accelerometer trust check — if measured acceleration magnitude deviates more than 0.2g from 1g, the filter relies more heavily on gyro integration (alpha increases to 0.995). Also wrote the PID controller module with anti-windup clamping, derivative-on-error, and runtime setGains() for live tuning from the dashboard.

---

## Entry 4 — April 3, 2026
**Commit:** `66d0fdc0` — changes for pfm wheel

**Objective:** Drive wheel motor control implementation and PWM configuration.

**Record:** Implemented drive wheel control through the L298N H-bridge. Configured LEDC PWM: channel 0 for forward, channel 1 for reverse, 1kHz frequency, 8-bit resolution (0-255 duty). Set up GPIO15 (IN1), GPIO16 (IN2), GPIO17 (ENA) with ENA held HIGH. Wrote setDriveWheel() function with direction inversion flag (DRIVE_INVERTED=true) to account for motor mounting orientation. Added deadzone compensation (DRIVE_DEADZONE=20) so commands below the motor's stiction threshold get bumped up. Added slew rate limiting (SLEW_RATE_DW=5 units per iteration) to prevent current spikes from sudden command changes. Investigated PFM vs PWM for the drive — confirmed the L298N uses standard PWM duty cycle control.

---

## Entry 5 — April 5, 2026
**Commit:** `c210de99` — progress demo motors

**Objective:** Motor testing for progress demo — flywheels and drive wheel verification.

**Record:** Wrote motor test firmware for the progress demo. Configured both Nidec flywheel motors: FL (BRAKE=5, PWM=8, DIR=6) and FR (BRAKE=39, PWM=42, DIR=40) using the NidecMotor class with 24kHz PWM at 10-bit resolution. The NidecMotor wrapper handles brake pin sequencing (pulse LOW then HIGH to release), direction pin, and PWM duty mapping from 0-400 command range to 0-1023 duty. Tested all three motors individually: flywheel L forward/reverse, flywheel R forward/reverse, drive wheel forward/reverse. Also implemented the full cascaded PID control architecture from the Xi et al. paper — Task 1 (stand-still balance) with pitch speed cascade and asymmetric roll P-D controller, and Task 2 (balance + drive) with direct drive component, lean feedforward, and priority-based flywheel power allocation.

---

## Entry 6 — April 6–15, 2026
**Development on Pi via SSH — no git commits**

**Objective:** Build the Raspberry Pi webserver and real-time dashboard.

**Record:** Developed the full Pi webserver stack directly on the Pi over SSH. app.py: Flask + Flask-SocketIO server on port 8080 with serial bridge thread that reads ESP32 telemetry (S,roll,pitch,yaw,driveRPM,flL,flR format) and pushes to browser via WebSocket at ~20Hz. Demo mode auto-activates when serial port unavailable — generates sinusoidal fake telemetry. dashboard.html: dark-themed control panel with JetBrains Mono font, Chart.js rolling IMU graph, WASD key grid with keyboard and click support, PID slider tabs (roll/yaw/drive) with live value display and "Send to Robot" button. dashboard.js: WebSocket event handlers for sensor_data, obstacle_data, dropoff_data; drive command emission at 12.5Hz repeat rate while keys held; PID gain storage per axis with slider track fill animation. All development done via nano/vim over SSH and tested by refreshing the browser — no git commits for this work as it was iterative on-device development.

---

## Entry 7 — April 16–20, 2026
**Development on Pi via SSH — no git commits**

**Objective:** Implement computer vision pipeline and integrate with dashboard.

**Record:** Wrote vision.py as a background thread running alongside Flask. Camera initialization via picamera2 for the Arducam 12MP (640x480 RGB888). ArUco detection using DICT_4X4_50 — chose smallest dictionary for fastest lookup. Distance estimation via bounding box area ratio: >10% frame = CLOSE (red), >3% = MEDIUM (amber), <3% = FAR (green). Chose area ratio over metric distance to avoid camera calibration dependency. Initial edge detection used row-density scanning — Canny edges in bottom 30% ROI, trigger when >25% of a row is edge pixels for 5 consecutive rows. Tested live on Pi — observed density at real drop-offs was only ~0.15, below the 0.25 threshold. Lowered threshold to 0.10 but got false positives on textured surfaces. Pivoted to contour-based approach: cv2.findContours on Canny output, trigger when contour spans >30% frame width with aspect ratio >5. Contour method proved more stable — removed density fallback entirely. Added debug overlays (ROI boundary, confidence readout, detection method label) directly on camera stream for live tuning.

---

## Entry 8 — April 20–24, 2026
**Development on Pi via SSH — no git commits**

**Objective:** Set up Pi WiFi hotspot and ESP32 OTA firmware updates.

**Record:** Created WiFi hotspot on Pi: sudo nmcli con add con-name RailRider type wifi ifname wlan0 wifi.mode ap wifi.ssid "RailRider" wifi-sec.key-mgmt wpa-psk wifi-sec.psk "railrider445" ipv4.method shared. ESP32 couldn't connect — WiFi.status() returned 1 (WL_NO_SSID_AVAIL). Wrote diagnostic firmware with WiFi.scanNetworks() — ESP32 saw RailRider at -17 RSSI but authentication failed. Root cause: Pi's NetworkManager creates mixed WPA/WPA2 by default, ESP32 has WPA-PSK disabled. Fix: sudo nmcli con modify RailRider 802-11-wireless-security.proto rsn (WPA2-only). Also forced 2.4GHz: 802-11-wireless.band bg. ESP32 connected successfully after both fixes. Configured ArduinoOTA with password auth and stopAll() on update start. First OTA upload succeeded — 757KB firmware in ~9 seconds. Installed PlatformIO on Pi (pip install platformio --break-system-packages), added ~/.local/bin to PATH. Established workflow: initial flash over UART from Pi, all subsequent via OTA from laptop.

---

## Entry 9 — April 24, 2026
**Development on Pi via SSH — no git commits**

**Objective:** Fix Pi serial port permissions and verify end-to-end communication.

**Record:** Pi couldn't open /dev/ttyS0 — Permission denied. Added pi to dialout group: sudo usermod -a -G dialout pi. Still failed after reboot. Ran sudo lsof /dev/ttyS0 — found login process holding port as serial console. Fixed via sudo raspi-config: Interface Options → Serial Port → No for login shell, Yes for hardware enabled. After reboot, serial opened. Discovered /dev/ttyS0 gave I/O errors — switched to /dev/ttyAMA0 which worked. Updated SERIAL_PORT in app.py. Verified full bidirectional flow: WASD commands appeared in ESP32 serial monitor as [PI→ESP] DRIVE CMD vx:1.000 vz:0.000, and ESP32 telemetry updated dashboard IMU readouts and chart in real time.

---

## Entry 10 — April 25, 2026
**Commit:** `7a9c3b9e` — edge and obstacle detection pi

**Objective:** Push verified vision system code to repository.

**Record:** Pushed the complete vision pipeline to the varun-pi-esp32 branch after live testing confirmed both detection methods working. ArUco tags detected with correct IDs, bounding boxes, and FAR/MEDIUM/CLOSE labels. Contour-based drop-off detection firing reliably at table edges with debug overlay showing ROI boundary and confidence values. Dashboard obstacle panel updating in real time, drop-off alert banner flashing on detection with 1-second auto-clear timeout. Event log populating with timestamped entries and filter buttons working correctly.

---

## Entry 11 — April 25, 2026
**Commit:** `eb58c41d` — changes

**Objective:** Dashboard refinements and bug fixes.

**Record:** Fixed critical JS bug — addLogEntry function was defined inside the socket.on("obstacle_data") callback due to missing closing });, making it globally inaccessible. Browser console showed "addLogEntry is not defined." Added the missing closure. Fixed corrupted JS lines where terminal rendering converted entry.style.display into markdown link syntax — used sed on the Pi to clean. Removed obstacle.js script tag from dashboard.html (file never existed, causing 404 on every load). Added cache buster ?v=3 to dashboard.js to force browser to load updated version. Removed Wheel Speeds section from dashboard — unnecessary for demo.

---

## Entry 12 — April 25, 2026
**Commit:** `63dba06c` — changes

**Objective:** Debug IMU SPI failure and document GPIO conflicts.

**Record:** LSM6DSO not detected over SPI — WHO_AM_I read returned 0x00. Wrote standalone SPI test firmware that reads register 0x0F (expected 0x6C for LSM6DSO). Read KiCad schematic to verify PCB traces — J_IMU1 connector maps CS=GPIO21, MOSI(SDA)=GPIO18, SCK(SCL)=GPIO14, MISO(SDO)=GPIO13. Cross-referenced against LSM6DSO datasheet: SDA=SDI=MOSI, SCL=SPC=SCK, SDO=MISO — PCB wiring is correct for SPI mode. Identified root cause: GPIO18 shared between IMU MOSI and COMMS_RX (UART from Pi). Both peripherals claim the pin simultaneously. Proposed fix: move UART to GPIO 43/44. Also documented secondary conflict: ENC_FR_B and ENC_DW_B both on GPIO38. Noted that SparkFun Qwiic LSM6DSO board requires cutting SDO jumper on back for SPI mode.

---

## Entry 13 — April 25–27, 2026
**Development on Pi and laptop — no git commits**

**Objective:** Implement Task 2 direct drive and auto-drive sequence.

**Record:** Modified runTask2() to add direct drive component for WASD control: int directDrive = (int)(driveVx * 200.0f) added on top of pitch PID output in the drive wheel target calculation. This gives immediate motor response while PID compensates for balance. Traced full WASD command path to verify: browser keydown → WebSocket drive_cmd → Pi formats D,vx,vz → UART → ESP32 Comms.poll() → handlePiCommand() stores driveVx/driveVz → runTask2() uses them. Confirmed CONTROL_TASK must be 2 for drive commands to take effect. Also wrote hardcoded auto-drive sequence for demo without Pi: after 1s IMU arm delay, drives forward at 0.5 speed for 2s, turns right at 0.5 yaw rate for 2s, then stops and balances indefinitely. Added [AUTO] phase transition logging to serial output.

---

## Entry 14 — April 28–30, 2026
**Development on Pi and laptop — no git commits**

**Objective:** Motor test firmware and verification scripts.

**Record:** Wrote comprehensive motor test firmware with state machine: enum TestPhase cycles through TEST_FL_FWD, TEST_FL_REV, TEST_FR_FWD, TEST_FR_REV, TEST_DW_FWD, TEST_DW_REV — each phase runs for 2 seconds with 1-second pauses. Triggered by typing "go" in serial monitor, repeatable. Flywheels tested at 200/400 command, drive wheel at 150/255 PWM. OTA-compatible — includes WiFi+ArduinoOTA setup with stopAll() on update start. Also wrote SPI diagnostic firmware that reads WHO_AM_I register with detailed status logging. All test firmwares include WiFi+OTA so wireless upload capability is never lost.

---

## Entry 15 — May 1–8, 2026
**Development on laptop — no git commits**

**Objective:** Demo preparation after Pi failure.

**Record:** Pi stopped functioning during final integration week — lost dashboard, camera vision, UART bridge, and OTA capability. Pivoted demo strategy: run app.py in demo mode on laptop (simulated telemetry, full dashboard UI functional), show ArUco detection via laptop webcam with printed tags, flash ESP32 via USB from laptop to show firmware boots and all subsystems initialize. Prepared printed demo materials: block diagram, high-level requirements, R&V tables for all 6 subsystems, control architecture summary with Xi et al. paper references, pin assignments table, vision system design rationale, OTA configuration details, and known issues section (GPIO18 conflict with root cause and fix, encoder pin sharing, WPA2 configuration). Wrote final report sections for Raspberry Pi and Vision Interface, Software Verification, and Vision Verification. Documented all engineering analysis for demo Team Knowledge section.