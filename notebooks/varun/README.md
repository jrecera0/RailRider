# Varun Sharma — Lab Notebook

---

## Entry 1 — March 4, 2026

**Objective:** Initial ESP32-S3 bringup and development environment setup.

**Record:** Set up PlatformIO project for the ESP32-S3-WROOM-1 on the devkit board. Configured platformio.ini with the espressif32 platform, esp32-s3-devkitc-1 board, and Arduino framework. Verified the toolchain compiled and uploaded a basic serial print program over USB. Confirmed serial monitor output at 115200 baud. This establishes the baseline development workflow for all future firmware work.

---

## Entry 2 — March 5, 2026

**Objective:** Bring up Pi-to-ESP32 UART communication and initial gyro/IMU testing.

**Record:** Wrote initial UART test code between the Raspberry Pi and ESP32. Configured the Pi's serial port on /dev/ttyS0 at 115200 baud and the ESP32's UART2 on GPIO17 (TX) and GPIO18 (RX). Tested bidirectional string transmission — Pi sends ASCII commands, ESP32 echoes back. Also began initial IMU gyroscope reads over SPI on the ESP32. Ran into permission issues on the Pi's serial port — noted for later fix with raspi-config and dialout group.

---

## Entry 3 — March 8–10, 2026

**Objective:** Support PCB schematic review and pin allocation for the dual-flywheel revision.

**Record:** Reviewed the PCB schematic Zhanshuo was developing in KiCad for the two-flywheel system. Mapped all GPIO assignments: Flywheel L (BRAKE=5, PWM=8, DIR=6), Flywheel R (BRAKE=39, PWM=42, DIR=40), Drive wheel (IN1=15, IN2=16, ENA=17), IMU SPI (CS=21, MOSI=18, SCK=14, MISO=13), UART to Pi (TX=17, RX=18), Encoders (FL: A=35/B=36, FR: A=37/B=38, DW: A=14/B=38). Noted potential conflict: GPIO18 is assigned to both IMU MOSI and COMMS_RX. Also noted ENC_FR_B and ENC_DW_B both on GPIO38. Flagged both for future resolution.

---

## Entry 4 — March 13–19, 2026

**Objective:** Develop the embedded control firmware structure — IMU, PID, encoder, and motor modules.

**Record:** Wrote modular firmware with separate header/source files: IMU.h/cpp (LSM6DSO over SPI with complementary filter, alpha=0.98, gyro low-pass at 0.85), PID.h/cpp (generic PID with anti-windup clamping, derivative-on-error, runtime gain updates via setGains()), Encoder.h/cpp (quadrature counting via ISR with IRAM_ATTR, RPM calculation every 50ms), Comms.h/cpp (UART2 parser for P and D command types, 50Hz telemetry output), NidecMotor.h (PWM at 24kHz/10-bit with brake/dir/PWM pin control), DebugLog.h (dual-output to Serial and Serial0 for USB and UART debugging). Structured main.cpp with Task 1 (stand-still balance) and Task 2 (balance + drive + turn) modes selectable via #define CONTROL_TASK.

---

## Entry 5 — March 29, 2026

**Objective:** Implement the cascaded PID control architecture following the Xi et al. unicycle paper.

**Record:** Implemented the three-axis decoupled control system from "Uncertainty-Handling Balance of a Unicycle Robot with Low-Power Flywheels" (Xi et al., IEICE 2026). Pitch axis: outer speed loop (pidPitchSpeed) compares target COM velocity against estimated VCOM, outputs target pitch angle; inner angle loop (pidPitchAngle) compares target pitch against IMU, outputs drive wheel PWM. COM velocity estimated as VCOM = ωR + α̇(R + r·cos α). Roll axis: asymmetric P-D controller with different gains for positive vs negative error (KP_POS=30, KP_NEG=40, KD_POS=0.12, KD_NEG=0.18), gain scheduling at 5° and 8° thresholds, quiet zone suppression below 2° error and 5°/s gyro rate. Yaw axis: lean feedforward θl = 0.7·arctan(ωz·V/g), pidYawRate for common-mode flywheel command, priority-based power allocation (roll first, yaw gets remaining headroom).

---

## Entry 6 — April 4–10, 2026

**Objective:** Build the Raspberry Pi webserver and real-time dashboard.

**Record:** Developed app.py (Flask + Flask-SocketIO) and dashboard.html/dashboard.js for the Pi webserver. The server runs on port 8080, bridges UART to/from ESP32, and pushes sensor data via WebSocket at ~20Hz. Dashboard features: live IMU readouts (roll/pitch/yaw) with Chart.js rolling graph, MJPEG camera stream at /stream, WASD drive controls mapping to vx/vz normalized commands, PID tuning sliders with roll/yaw/drive tabs and "Send to Robot" button. Serial reader thread parses incoming S,roll,pitch,yaw,driveRPM,flL,flR lines and emits sensor_data events. Drive commands emit as D,vx,vz over UART, PID updates as P,axis,kp,ki,kd. Implemented demo mode — when serial port unavailable, generates sinusoidal fake telemetry so the dashboard can be developed independently of hardware.

---

## Entry 7 — April 11–15, 2026

**Objective:** Implement the computer vision pipeline — ArUco detection and edge/drop-off detection.

**Record:** Wrote vision.py as a background thread using picamera2 for the Arducam 12MP camera. ArUco detection uses DICT_4X4_50 with area-ratio proximity estimation: >10% frame = CLOSE (red), >3% = MEDIUM (amber), <3% = FAR (green). Chose area ratio over metric distance to avoid needing camera calibration. Initial edge detection used row-density scanning: crop bottom 30% ROI, Canny (50/150), count edge pixels per row, trigger when >25% density for 5 consecutive rows. Tested on Pi — observed edge density at real drop-offs was only ~0.15, below the 0.25 threshold. Lowered to 0.10 with MIN_ROWS_TRIGGERED=3, but still got false positives on textured surfaces. Pivoted to contour-based approach: cv2.findContours on the Canny output, declare drop-off when any contour spans >30% frame width with aspect ratio >5. Contour method proved more stable — fewer false positives, more direct description of what a drop-off looks like. Removed density fallback entirely after contour validation.

---

## Entry 8 — April 15–18, 2026

**Objective:** Integrate vision detections into the dashboard with alerts and event logging.

**Record:** Added obstacle detection panel to dashboard showing ArUco tag IDs with distance labels and colored badges. Added drop-off alert banner — red, pulsing, auto-clears after 1 second via client-side setTimeout (vision thread only emits on detection, never emits "all clear" to avoid spamming). Added timestamped event log panel with ALL/OBSTACLES/DROP-OFFS filter buttons, capped at 100 entries. Hit a bug: addLogEntry function was defined inside the socket.on("obstacle_data") callback due to a missing closing });, making it inaccessible globally. Found via browser console — "addLogEntry is not defined." Fixed by adding the missing closure. Also found entry.style.display lines corrupted by terminal rendering into [entry.style](http://entry.style).display — fixed with sed on the Pi.

---

## Entry 9 — April 18–20, 2026

**Objective:** Set up Pi WiFi hotspot and ESP32 OTA firmware updates.

**Record:** Created WiFi hotspot on Pi using nmcli: SSID "RailRider", password "railrider445", ipv4.method shared. ESP32 couldn't connect — status=1 (WL_NO_SSID_AVAIL). Ran WiFi.scanNetworks() diagnostic — ESP32 saw RailRider at -17 RSSI (excellent signal) but authentication failed. Root cause: Pi's NetworkManager creates mixed WPA/WPA2 by default, and ESP32 has WPA-PSK disabled. Fix: sudo nmcli con modify RailRider 802-11-wireless-security.proto rsn (WPA2-only). Also had to force 2.4GHz band since ESP32 doesn't support 5GHz: 802-11-wireless.band bg. After fixes, ESP32 connected successfully. Configured ArduinoOTA with password authentication and stopAll() on update start. First OTA upload from laptop: pio run -t upload -e esp32-s3-ota — succeeded. Monitored ESP32 output via Pi UART: pio device monitor -b 115200 on /dev/ttyAMA0.

---

## Entry 10 — April 20–22, 2026

**Objective:** Debug IMU SPI communication failure on the PCB.

**Record:** After assembling the final PCB, the LSM6DSO was not detected over SPI — WHO_AM_I read returned 0x00. Systematic debugging: wrote standalone SPI test firmware that reads register 0x0F (WHO_AM_I, expected 0x6C). Confirmed GPIO assignments match PCB traces by reading KiCad schematic — J_IMU1 connector maps CS=GPIO21, MOSI(SDA)=GPIO18, SCK(SCL)=GPIO14, MISO(SDO)=GPIO13. Verified against LSM6DSO datasheet: SDA=SDI=MOSI, SCL=SPC=SCK, SDO=MISO, CS=CS — PCB mapping is correct. Identified root cause: GPIO18 is shared between IMU MOSI and COMMS_RX (UART from Pi). Both peripherals claim the pin, preventing SPI from working. Solution: move UART to GPIO 43/44 (free on the board). Also noted: SparkFun Qwiic LSM6DSO board requires cutting the SDO jumper on the back to enable SPI mode — by default SDO is pulled to VDD for I2C address selection.

---

## Entry 11 — April 22–24, 2026

**Objective:** Implement and test drive wheel control via WASD commands.

**Record:** Traced the full WASD command path: browser keydown emits drive_cmd WebSocket event → Pi formats as D,vx,vz\n over UART → ESP32 Comms.poll() parses into PiCommand with type DRIVE_CMD → handlePiCommand() stores driveVx/driveVz → runTask2() uses them. Identified that CONTROL_TASK must be 2 for drive commands to have any effect — Task 1 ignores driveVx entirely. Modified runTask2() to add direct drive component: int directDrive = (int)(driveVx * 200.0f) added on top of PID pitch correction, so WASD gives immediate motor response while PID compensates for balance. Wrote standalone motor test firmware with state machine: sequentially tests FL forward/reverse, FR forward/reverse, DW forward/reverse — each 2 seconds, triggered by typing "go" in serial monitor. Also wrote auto-drive sequence for demo without Pi: hardcoded 2s forward at 0.5 speed, then 2s turn right at 0.5 yaw rate, then stop and balance.

---

## Entry 12 — April 24–25, 2026

**Objective:** Fix Pi serial port permissions and verify end-to-end UART communication.

**Record:** Pi couldn't open /dev/ttyS0 — Permission denied. Added pi user to dialout group: sudo usermod -a -G dialout pi. Still failed. Ran lsof /dev/ttyS0 — found login process (PID 2754) holding the port as a serial console. Fixed via sudo raspi-config → Interface Options → Serial Port → No for login shell, Yes for hardware enabled. After reboot, serial opened successfully. Also discovered /dev/ttyS0 gave I/O errors — switched to /dev/ttyAMA0 which worked correctly. Verified with ls -l /dev/serial* showing serial0 → ttyS0. Updated SERIAL_PORT in app.py to /dev/ttyAMA0. Confirmed bidirectional data flow: dashboard WASD commands appeared in ESP32 serial monitor as [PI→ESP] DRIVE CMD, and ESP32 telemetry appeared on dashboard.

---

## Entry 13 — April 25–27, 2026

**Objective:** Install PlatformIO on Pi and establish UART-based firmware flashing workflow.

**Record:** Installed PlatformIO on the Pi: pip install platformio --break-system-packages. Binary installed to ~/.local/bin — not on PATH. Fixed with export PATH="$HOME/.local/bin:$PATH" and added to ~/.bashrc. Successfully flashed ESP32 over UART from the Pi: pio run -t upload -e esp32-s3-devkitc-1, auto-detected /dev/ttyAMA0. Important: must kill app.py first (pkill -f app.py) or the serial port is busy. Established workflow: flash minimal OTA firmware over UART from Pi → confirm WiFi connection → all subsequent uploads via OTA from laptop. Key lesson: never flash firmware without WiFi+OTA code included, otherwise lose wireless access and must go back to UART.

---

## Entry 14 — April 27–28, 2026

**Objective:** Dashboard refinements — event logging, obstacle.js cleanup, cache busting.

**Record:** Removed obstacle.js script tag from dashboard.html — file never existed, was causing 404 errors on every page load which may have interfered with subsequent script execution. Added cache buster ?v=3 to dashboard.js script tag to force browser to load updated JS instead of cached version. Removed Wheel Speeds section from dashboard (drive/flywheel RPM cards) — unnecessary for demo. Verified logs panel working: obstacle detections log with tag ID, distance, area ratio, and coordinates; drop-off detections log with edge y-coordinate, confidence, and method. Filter buttons correctly show/hide entries by type. Pushed all updated files to Pi via scp and verified with hard refresh (Cmd+Shift+R).

---

## Entry 15 — May 1–8, 2026

**Objective:** Prepare demo materials and final integration documentation.

**Record:** Pi stopped functioning during final integration week — lost dashboard, camera vision, UART bridge, and OTA capability. Pivoted demo strategy: run dashboard in demo mode on laptop (simulated telemetry, full UI functional), show ArUco detection via laptop webcam with printed tags, flash ESP32 via USB to show firmware boots and initializes all subsystems, prepare engineering explanations for what didn't work and why. Generated printed demo materials document with: block diagram, high-level requirements, R&V tables for all 6 subsystems, control architecture summary, pin assignments, vision system description, OTA setup details, and known issues (GPIO18 conflict, encoder pin sharing, WPA2 fix). Wrote final report sections for Raspberry Pi and Vision Interface (design), Software Verification, and Vision Verification. Documented all known issues with root causes and proposed fixes for future work.