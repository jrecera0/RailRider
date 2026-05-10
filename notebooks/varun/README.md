# Varun's Worklog

[[_TOC_]]

# 2026-03-04: ESP32 Initial Bringup
**Commit:** `48f27c01` — esp32 initial test

Set up the PlatformIO development environment for the ESP32-S3-WROOM-1 devkit. Configured `platformio.ini` with `espressif32` platform, `esp32-s3-devkitc-1` board, and Arduino framework at 115200 baud monitor speed. Compiled and uploaded a basic serial test program over USB to verify the toolchain works end to end. Confirmed serial monitor output on the laptop. This establishes the baseline project structure that all future firmware builds on — every subsequent commit adds modules to this skeleton.

# 2026-03-05: Pi + Control + Gyro Initial Integration
**Commit:** `f8a09422` — pi+control+gyro

Wrote the initial UART bridge between the Raspberry Pi and ESP32. Configured the Pi's serial port on `/dev/ttyS0` at 115200 baud and the ESP32's UART2 on GPIO17 (TX) and GPIO18 (RX). Tested bidirectional ASCII string transmission — Pi sends commands, ESP32 echoes back. Also began initial gyroscope/IMU reads over SPI using the SparkFun LSM6DSO library. SPI bus initializes but WHO_AM_I validation deferred to final PCB hardware. Started structuring the modular firmware architecture with separate files for IMU, PID, Comms, and Encoder subsystems.

Ran into permission issues with the Pi's serial port — `/dev/ttyS0` returned `Permission denied`. Noted for later resolution with `raspi-config` and the `dialout` group.

# 2026-03-31: IMU Driver and Complementary Filter
**Commits:** `d08fb65c` — new changes, `e7b6c4d3` — changes to IMU

Developed the full `IMU.cpp` driver for the LSM6DSO over SPI. Pin assignments match the PCB layout: CS=21, MOSI=18, SCK=14, MISO=13. Implemented a complementary filter for roll/pitch estimation with α=0.98 and a gyro low-pass filter with coefficient 0.85. Added axis remapping to match the robot's physical orientation — the camera faces +x in the robot frame, so accelerometer and gyro axes are swapped:

```cpp
float accX = -_imu.readFloatAccelY();
float accY =  _imu.readFloatAccelZ();
float accZ =  _imu.readFloatAccelX();
```

Added an accelerometer trust check: if the measured acceleration magnitude deviates more than 0.2g from 1.0g (indicating the robot is accelerating rather than just sitting under gravity), the filter increases its reliance on gyro integration by bumping α from 0.98 to 0.995. This prevents noisy accelerometer data from corrupting the angle estimate during dynamic motion.

Also wrote `PID.cpp` with anti-windup clamping (configurable integral limit), derivative-on-error, and a runtime `setGains()` method that resets the integrator on gain change to prevent windup jumps. This enables live tuning from the dashboard without restarting the control loop.

![IMU Readings](Screenshot_2026-05-09_at_8.58.18_PM.png)
# 2026-04-03: Drive Wheel Motor Control
**Commit:** `66d0fdc0` — changes for pfm wheel

Implemented drive wheel control through the L298N H-bridge. Configured LEDC PWM on the ESP32: channel 0 for forward (IN1, GPIO15), channel 1 for reverse (IN2, GPIO16), 1kHz frequency, 8-bit resolution (0–255 duty cycle). ENA (GPIO17) held HIGH permanently.

Wrote `setDriveWheel()` with a direction inversion flag (`DRIVE_INVERTED = true`) to account for the motor's physical mounting orientation — without it, "forward" in code would be "reverse" on the robot. Added dead-zone compensation (`DRIVE_DEADZONE = 20`) so PID outputs below the motor's stiction threshold get bumped up to the minimum effective command. Added slew rate limiting (`SLEW_RATE_DW = 5` units per loop iteration) to prevent current spikes from sudden command changes that could cause brownouts on the 12V rail.

Investigated PFM vs PWM for the Nidec flywheel motors after James's findings that the built-in motor driver expects PFM-style input. The drive wheel itself uses standard PWM via the L298N.

# 2026-04-05: Motor Testing for Progress Demo
**Commit:** `c210de99` — progress demo motors

Wrote motor test firmware for the progress demo. Configured both Nidec flywheel motors using the `NidecMotor` class: FL (BRAKE=5, PWM=8, DIR=6) and FR (BRAKE=39, PWM=42, DIR=40) with 24kHz PWM at 10-bit resolution. The NidecMotor wrapper handles the brake pin sequencing (pulse LOW then HIGH to release brake), direction pin, and PWM duty mapping from a 0–400 command range to 0–1023 hardware duty.

Tested all three motors individually on the bench: flywheel L forward/reverse, flywheel R forward/reverse, drive wheel forward/reverse. Flywheels spin up but exhibit the stuttering behavior James identified — the built-in motor controller seems to fight our external commands when the shaft is under load from the flywheel mass.

Also implemented the full cascaded PID control architecture based on the Xi et al. paper in this commit:
- **Task 1** (stand-still balance): pitch speed cascade (`pidPitchSpeed` → `pidPitchAngle` → drive wheel PWM), asymmetric roll P-D controller with gain scheduling, quiet zone suppression
- **Task 2** (balance + drive): adds direct drive component (`driveVx × 200` on top of PID output), lean feedforward for coordinated turning (`θl = 0.7·arctan(ωz·V/g)`), priority-based flywheel power allocation (roll first, yaw gets remaining headroom)

COM velocity estimation implemented as `VCOM = ωR + α̇(R + r·cos α)` following Equation 5 of the paper.

# 2026-04-06–15: Pi Webserver and Dashboard Development
**Development on Pi via SSH — no git commits**

Built the entire Pi webserver stack directly on the Pi over SSH using `nano` and `scp`. This was iterative on-device development — changes were tested immediately by refreshing the browser, which made git commits impractical for the rapid edit-test cycle.

**`app.py`:** Flask + Flask-SocketIO server on port 8080. Serial bridge thread reads ESP32 telemetry (`S,roll,pitch,yaw,driveRPM,flL,flR\n` format) from `/dev/ttyAMA0` and pushes parsed values to the browser via WebSocket `sensor_data` events at ~20Hz. Drive commands from the browser are formatted as `D,vx,vz\n` and PID updates as `P,axis,kp,ki,kd\n` and written over UART. Demo mode auto-activates when the serial port is unavailable — generates sinusoidal fake IMU data so the dashboard can be developed independently of hardware.

**`dashboard.html` + `dashboard.js`:** Dark-themed control panel using JetBrains Mono and Barlow Condensed fonts. Features include:
- Live IMU readouts (roll/pitch/yaw) with colored accent bars per axis
- Chart.js rolling line graph (120-point window, 3 datasets)
- WASD drive grid with keyboard and click/touch support, 12.5Hz repeat rate while held
- PID tuning sliders with roll/yaw/drive axis tabs, per-axis gain storage, slider track fill animation, and "Send to Robot" button with visual feedback
- Connection status indicator with live Hz counter
- Bottom status bar showing serial port, last packet time, and packet count

All CSS uses CSS variables for theming — consistent dark palette across all panels.

![Dashboard initial](dashboard_empty.png)

# 2026-04-16–20: Computer Vision Pipeline
**Development on Pi via SSH — no git commits**

Wrote `vision.py` as a background thread running alongside the Flask server. Camera initialization via `picamera2` for the Arducam 12MP at 640×480 RGB888 through the Pi's CSI interface.

**ArUco Tag Detection:** OpenCV ArUco detector configured with `DICT_4X4_50` — smallest dictionary for fastest lookup. For each detected tag: bounding box with polyline outline and corner dots, tag ID label with colored background, center crosshair marker, and distance estimation via bounding box area as a fraction of total frame area. Thresholds: >10% = CLOSE (red), >3% = MEDIUM (amber), <3% = FAR (green). Chose area ratio over metric distance estimation because it doesn't require camera calibration or knowledge of the physical tag size — simpler and more robust for the inspection use case where we only need relative proximity, not centimeter accuracy.

**Edge / Drop-Off Detection — v1 (Row Density):** Initial approach cropped the bottom 30% of each frame as the ROI, converted to grayscale, applied 5×5 Gaussian blur, ran Canny edge detection (thresholds 50/150), then scanned each horizontal row counting edge pixels. Triggered when >25% of a row was edge pixels for 5 consecutive rows. During live testing on the Pi, observed that real drop-offs only produced density of ~0.15, well below the 0.25 threshold. Lowered threshold to 0.10 with `MIN_ROWS_TRIGGERED = 3`, but started getting false positives on textured surfaces like patterned tile — scattered texture edges satisfied the density threshold without forming a coherent horizontal line.

**Edge / Drop-Off Detection — v2 (Contour):** Replaced row-density with contour-based approach. Same preprocessing (ROI crop → grayscale → blur → Canny), but then runs `cv2.findContours` to find connected edge regions. Drop-off declared when a contour spans >30% of frame width (`CONTOUR_WIDTH_THRESH`) with aspect ratio >5 (`CONTOUR_ASPECT_THRESH`). This directly asks "is there a single wide horizontal edge?" rather than counting scattered pixels. Tested both methods side by side on the Pi using debug overlays (ROI boundary line, confidence readout, detection method label) — contour method proved more stable with fewer false positives. Removed density fallback entirely after validation.

**Frame Annotation and Streaming:** Both detection results drawn directly onto frames before JPEG encoding at 70% quality. Annotated frames served through Flask `/stream` route as multipart MJPEG. Detection events emitted via WebSocket `obstacle_data` and `dropoff_data` events to the dashboard.

# 2026-04-20–24: OTA Setup and WiFi Hotspot
**Development on Pi via SSH — no git commits**

Set up over-the-air firmware updates to eliminate the need for USB cables during iterative development.

**Pi Hotspot Configuration:**
```bash
sudo nmcli con add con-name RailRider type wifi ifname wlan0 \
    wifi.mode ap wifi.ssid "RailRider" \
    wifi-sec.key-mgmt wpa-psk wifi-sec.psk "railrider445" \
    ipv4.method shared
```

ESP32 couldn't connect — `WiFi.status()` returned 1 (`WL_NO_SSID_AVAIL`). Wrote diagnostic firmware with `WiFi.scanNetworks()` — ESP32 saw `RailRider` at -17 RSSI (excellent signal) but authentication consistently failed. Root cause identified: Pi's NetworkManager creates mixed WPA/WPA2 by default, and the ESP32 has WPA-PSK (WPA1) disabled in its WiFi stack. Fixed with:
```bash
sudo nmcli con modify RailRider 802-11-wireless-security.proto rsn
```
Also had to force 2.4GHz band since the ESP32-S3 doesn't support 5GHz:
```bash
sudo nmcli con modify RailRider 802-11-wireless.band bg
```

After both fixes, ESP32 connected successfully. Configured ArduinoOTA with password authentication (`"railrider"`) and `stopAll()` call in the `onStart` callback to kill motors during firmware writes. First OTA upload from laptop succeeded — 757KB firmware uploaded in ~9 seconds.

Also installed PlatformIO on the Pi (`pip install platformio --break-system-packages`) and added `~/.local/bin` to PATH for UART-based flashing as a fallback. Established the workflow: initial flash over UART from Pi → confirm WiFi connection → all subsequent uploads via OTA from laptop.

# 2026-04-24: Serial Port Debugging
**Development on Pi via SSH — no git commits**

Pi couldn't open `/dev/ttyS0` — `Permission denied`. Added `pi` user to `dialout` group:
```bash
sudo usermod -a -G dialout pi
```
Still failed after reboot. Ran `sudo lsof /dev/ttyS0` and found the `login` process (PID 2754) holding the port as the serial console — three file descriptors (stdin, stdout, stderr) all pointed at `/dev/ttyS0`. Fixed via `sudo raspi-config` → Interface Options → Serial Port → No for login shell, Yes for hardware enabled. The Pi rebooted and SSH dropped as expected.

After reconnecting, serial opened successfully but `/dev/ttyS0` gave I/O errors. Switched to `/dev/ttyAMA0` which worked correctly. Verified with `ls -l /dev/serial*` showing `serial0 → ttyS0`. Updated `SERIAL_PORT` in `app.py` to `/dev/ttyAMA0`.

Verified full bidirectional data flow: WASD commands from the dashboard appeared in the ESP32 serial monitor as `[PI→ESP] DRIVE CMD vx:1.000 vz:0.000`, and ESP32 telemetry updated the dashboard IMU readouts and chart in real time. The `[SERIAL] (demo) would send: D,1.0,0.0` log lines confirmed the full browser → WebSocket → Pi → UART path was functional.

# 2026-04-25: Vision System Push + Dashboard Bug Fixes
**Commits:** `7a9c3b9e` — edge and obstacle detection pi, `eb58c41d` — changes, `63dba06c` — changes

Pushed the complete vision pipeline to the `varun-pi-esp32` branch after live testing confirmed both detection methods working. ArUco tags detected with correct IDs, bounding boxes, and FAR/MEDIUM/CLOSE labels. Contour-based drop-off detection firing reliably at table edges with debug overlay showing ROI boundary and confidence values.

**Dashboard bug — `addLogEntry` not defined:** The event log panel showed "No events logged yet" despite detections firing. Browser console revealed `Uncaught ReferenceError: addLogEntry is not defined`. Root cause: the `addLogEntry` function definition was placed inside the `socket.on("obstacle_data")` callback due to a missing closing `});`, making it scoped inside that callback instead of globally accessible. Fixed by adding the missing closure before the log system code.

**JS file corruption:** Lines containing `entry.style.display` were getting corrupted into `[entry.style](http://entry.style).display` — the terminal or chat interface was converting `.style` patterns into markdown-style clickable links. Fixed with sed on the Pi:
```bash
sed -i 's/\[entry\.style\](http:\/\/entry\.style)/entry.style/g' dashboard.js
```
Same corruption affected `d.id`, `d.center`, and `detections.map` in other parts of the file. All fixed with similar sed commands.

Other fixes in this session: removed `obstacle.js` script tag from `dashboard.html` (file never existed, causing 404 on every page load), added cache buster `?v=3` to `dashboard.js` to force browser to load updated version, removed Wheel Speeds section from dashboard.

![Dashboard Complete](Screenshot_2026-05-09_at_9.08.43_PM.png)

# 2026-04-25: IMU SPI Debug
**Included in commit:** `63dba06c` — changes

LSM6DSO not detected over SPI — serial monitor showed `[IMU] LSM6DSO not found over SPI. Check: CS=21 MOSI=18 SCK=14 MISO=13`. Wrote standalone SPI test firmware that sends `0x8F` (read bit | WHO_AM_I register address `0x0F`) and checks for the expected response of `0x6C`. Got `0x00` back — no communication at all.

Read the KiCad schematic to verify PCB traces. Found the `J_IMU1` connector (8-pin JST XH) by searching for GPIO labels near coordinates x≈224, sorted by y-position:
- Pin 3 (CS) → GPIO 21
- Pin 4 (MOSI/SDA) → GPIO 18
- Pin 5 (SCK/SCL) → GPIO 14
- Pin 6 (MISO/SDO) → GPIO 13
- Pin 7 (INT1) → GPIO 47
- Pin 8 (INT2) → GPIO 48

Cross-referenced against the LSM6DSO datasheet and multiple sources (ST application note AN5192, SparkFun hookup guide, Pololu carrier docs): SDA = SDI = MOSI, SCL = SPC = SCK, SDO = MISO, CS = CS. PCB wiring is correct for SPI mode.

**Root cause identified:** GPIO 18 is assigned to both IMU MOSI (SPI data in) and `COMMS_RX` (UART2 RX from Pi). Both peripherals claim the same pin — the UART init runs after IMU init but the pin conflict prevents SPI from functioning. Proposed fix: move UART to GPIO 43/44 which are free on the PCB.

Secondary issues documented:
- `ENC_FR_B` and `ENC_DW_B` both mapped to GPIO 38 — two encoder B channels on the same pin means one or both give incorrect direction readings
- SparkFun Qwiic LSM6DSO breakout board requires cutting the SDO jumper on the back for SPI mode — by default SDO is pulled to VDD for I2C address selection, which interferes with SPI MISO

# 2026-04-25: Task 2 Direct Drive and Auto-Drive Sequence
**Development on Pi and laptop — no git commits**

Modified `runTask2()` to add a direct drive component for WASD control:
```cpp
int directDrive = (int)(driveVx * 200.0f);
int targetDW = addDeadzone((int)roundf(pitchCmd) + directDrive, DRIVE_DEADZONE, 255);
```
This adds immediate motor response on top of the pitch PID output — pressing W gives +200 PWM to the drive wheel while the PID simultaneously compensates to maintain balance. Without the direct component, the drive response goes through two PID stages (speed → pitch → motor) which adds latency.

Traced the full WASD command path to verify integration:
1. Browser `keydown` → WebSocket `drive_cmd` event with `{vx: 1.0, vz: 0.0}`
2. Pi `on_drive_cmd` handler formats `D,1.0,0.0\n` and calls `serial_conn.write()`
3. ESP32 `Comms::poll()` reads line, `parseLine()` splits on commas, returns `PiCommand` with `type = DRIVE_CMD`
4. `handlePiCommand()` stores `driveVx = 1.0, driveVz = 0.0`
5. `runTask2()` uses `driveVx` to compute `directDrive` and `driveVz` for yaw rate target

Confirmed `CONTROL_TASK` must be 2 — Task 1 ignores `driveVx` entirely, drive wheel only responds to pitch PID for stationary balance.

Also wrote hardcoded auto-drive sequence for demo without Pi: after the 1-second IMU arm delay, robot drives forward at 0.5 speed for 2 seconds, turns right at 0.5 yaw rate for 2 seconds, then stops and balances indefinitely. Phase transitions logged as `[AUTO] Phase 1: FORWARD`, etc.

![Drive Commands](Screenshot_2026-05-09_at_9.20.40_PM.png)

# 2026-04-26: Motor Test Firmware
**Development on laptop — no git commits**

Wrote comprehensive motor test firmware with a state-machine architecture. Enum `TestPhase` cycles through: `TEST_FL_FWD` → `TEST_FL_REV` → `TEST_FL_STOP` → `TEST_FR_FWD` → `TEST_FR_REV` → `TEST_FR_STOP` → `TEST_DW_FWD` → `TEST_DW_REV` → `TEST_DW_STOP` → `TEST_DONE`. Each spin phase runs for 2 seconds with 1-second pauses between tests. Triggered by typing `go` in the serial monitor, repeatable after completion.

Flywheels tested at 200/400 command (half speed), drive wheel at 150/255 PWM. Each phase logs its test number and motor state: `[TEST 3/6] Flywheel R — FORWARD @ 200/400`.

All test firmwares include WiFi + ArduinoOTA setup with `stopAll()` on OTA start, so wireless upload capability is never lost. This was a hard lesson learned — one early test flash without OTA code required going back to UART to recover.

# 2026-04-27: Demo Preparation After Pi Failure
**Development on laptop — no git commits**

Raspberry Pi stopped functioning during final integration week — lost the dashboard, camera vision, UART bridge, and OTA capability. Root cause was likely the 12V short from an exposed Nidec motor wire that also killed one of the flywheel motors and the PCB.

Pivoted demo strategy to show as much working functionality as possible without the Pi:
- Run `app.py` in demo mode on the laptop — simulated sinusoidal telemetry, full dashboard UI functional with WASD controls, PID sliders, live chart, and connection indicators
- Show ArUco tag detection via laptop webcam with printed tags — same `vision.py` code falls back to `cv2.VideoCapture(0)` when picamera2 is unavailable
- Flash ESP32 via USB from laptop to show firmware boots and all subsystems initialize (IMU, encoders, motors, WiFi)
- Walk through the full command trace and control architecture on printed materials

Prepared printed demo materials document containing: system block diagram with data flow table, all four high-level requirements, R&V tables for all 6 subsystems (Power, Motor Drive, Sensing, Control, Compute, Vision), control architecture summary following Xi et al. with equations for COM velocity, lean feedforward, and flywheel power allocation, PCB pin assignments table, vision system design rationale with contour vs density tradeoff analysis, OTA configuration details, and known issues section documenting GPIO 18 conflict, encoder pin sharing, and WPA2 configuration fix with root causes and proposed solutions.

Wrote final report LaTeX sections for Raspberry Pi and Vision Interface (design), Software Verification, and Vision Verification.