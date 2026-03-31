# RailRider Pi Webserver

## Setup

```bash
pip install -r requirements.txt
python app.py
```

Then open http://<pi-ip>:5000 on any device on the same WiFi.

## File structure

```
railrider_pi/
├── app.py               # Flask server, serial bridge, camera stream
├── requirements.txt
├── templates/
│   └── dashboard.html   # Full dashboard UI
└── static/
    └── js/
        └── dashboard.js # WebSocket, chart, WASD, PID logic
```

## UART protocol

ESP32 → Pi (50Hz):
  S,roll,pitch,yaw,driveRPM,flywheelL,flywheelR\n
  e.g. S,2.3,-0.1,0.5,120,3200,3180

Pi → ESP32 (on change):
  P,axis,kp,ki,kd\n     e.g. P,roll,1.2,0.01,0.4
  D,vx,vz\n             e.g. D,0.5,0.0

## Serial port

Default: /dev/ttyS0 at 115200 baud.
Change SERIAL_PORT in app.py if your Pi uses a different port.
Common alternatives: /dev/ttyAMA0, /dev/ttyUSB0

## Demo mode

If no ESP32 is connected, the server runs in demo mode with
simulated sine-wave sensor data so you can test the UI.

## Camera

Uses picamera2. If no camera is attached, a placeholder is served.
To disable the picamera2 import: comment out the try block in
get_camera_frames() and it will fall through to the placeholder.
