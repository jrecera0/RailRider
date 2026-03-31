"""
RailRider Pi Webserver
Flask + Flask-SocketIO + picamera2

Routes:
  GET  /           → dashboard HTML
  GET  /stream     → MJPEG camera feed
  WS   sensor_data → live IMU/encoder data pushed to browser (~20Hz)
  WS   pid_update  → browser sends new kP/kI/kD → forwarded to ESP32
  WS   drive_cmd   → browser sends WASD → forwarded to ESP32
"""

import threading
import time
import serial
import serial.tools.list_ports

from flask import Flask, render_template, Response
from flask_socketio import SocketIO, emit

# ── Config ────────────────────────────────────────────────────────────────────
SERIAL_PORT   = "/dev/ttyS0"   # change to /dev/ttyAMA0 if needed
SERIAL_BAUD   = 115200
CAMERA_WIDTH  = 640
CAMERA_HEIGHT = 480
CAMERA_FPS    = 30

# ── App init ──────────────────────────────────────────────────────────────────
app = Flask(__name__)
app.config["SECRET_KEY"] = "railrider-secret"
socketio = SocketIO(app, cors_allowed_origins="*", async_mode="threading")

# ── Shared state ──────────────────────────────────────────────────────────────
sensor_state = {
    "roll": 0.0, "pitch": 0.0, "yaw": 0.0,
    "drive_rpm": 0.0, "flywheel_l": 0.0, "flywheel_r": 0.0,
    "timestamp": 0.0,
}
state_lock  = threading.Lock()
serial_conn = None

# ── Serial bridge ─────────────────────────────────────────────────────────────

def open_serial():
    """Try to open the ESP32 serial port. Returns connection or None."""
    global serial_conn
    try:
        serial_conn = serial.Serial(SERIAL_PORT, SERIAL_BAUD, timeout=0.1)
        print(f"[SERIAL] Connected on {SERIAL_PORT} @ {SERIAL_BAUD}")
        return serial_conn
    except serial.SerialException as e:
        print(f"[SERIAL] Could not open {SERIAL_PORT}: {e}")
        print("[SERIAL] Running in demo mode — fake sensor data will be used.")
        return None


def parse_sensor_line(line: str):
    """
    Parse ESP32 → Pi packet:
      "S,roll,pitch,yaw,driveRPM,flywheelL,flywheelR\n"
    Returns dict or None on parse error.
    """
    line = line.strip()
    if not line.startswith("S,"):
        return None
    parts = line.split(",")
    if len(parts) != 7:
        return None
    try:
        return {
            "roll":       float(parts[1]),
            "pitch":      float(parts[2]),
            "yaw":        float(parts[3]),
            "drive_rpm":  float(parts[4]),
            "flywheel_l": float(parts[5]),
            "flywheel_r": float(parts[6]),
            "timestamp":  time.time(),
        }
    except ValueError:
        return None


def serial_reader_thread():
    """Continuously read lines from ESP32, update sensor_state, emit to browser."""
    conn = open_serial()
    while True:
        if conn is None:
            # Demo mode: emit fake sine-wave data
            t = time.time()
            import math
            fake = {
                "roll":       round(10 * math.sin(t * 0.5), 2),
                "pitch":      round(5  * math.sin(t * 0.3 + 1), 2),
                "yaw":        round(20 * math.sin(t * 0.1), 2),
                "drive_rpm":  round(abs(200 * math.sin(t * 0.2)), 1),
                "flywheel_l": round(3000 + 500 * math.sin(t * 0.4), 1),
                "flywheel_r": round(3000 + 500 * math.sin(t * 0.4 + 0.2), 1),
                "timestamp":  t,
            }
            with state_lock:
                sensor_state.update(fake)
            socketio.emit("sensor_data", fake)
            time.sleep(0.05)   # 20 Hz
            continue

        try:
            raw = conn.readline().decode("utf-8", errors="ignore")
            if not raw:
                continue
            data = parse_sensor_line(raw)
            if data:
                with state_lock:
                    sensor_state.update(data)
                socketio.emit("sensor_data", data)
        except serial.SerialException:
            print("[SERIAL] Connection lost. Retrying in 3s...")
            conn = None
            time.sleep(3)
            conn = open_serial()


def send_to_esp32(message: str):
    """Send a newline-terminated string to the ESP32."""
    if serial_conn and serial_conn.is_open:
        try:
            serial_conn.write((message + "\n").encode("utf-8"))
        except serial.SerialException as e:
            print(f"[SERIAL] Write error: {e}")
    else:
        print(f"[SERIAL] (demo) would send: {message}")

# ── Camera stream ─────────────────────────────────────────────────────────────

def get_camera_frames():
    """
    Generator that yields MJPEG frames.
    Uses picamera2 if available, otherwise yields a placeholder frame.
    """
    try:
        from picamera2 import Picamera2
        cam = Picamera2()
        config = cam.create_preview_configuration(
            main={"size": (CAMERA_WIDTH, CAMERA_HEIGHT), "format": "RGB888"}
        )
        cam.configure(config)
        cam.start()
        import io
        from PIL import Image

        while True:
            frame = cam.capture_array()
            img = Image.fromarray(frame)
            buf = io.BytesIO()
            img.save(buf, format="JPEG", quality=70)
            yield (
                b"--frame\r\n"
                b"Content-Type: image/jpeg\r\n\r\n"
                + buf.getvalue()
                + b"\r\n"
            )
    except Exception as e:
        print(f"[CAMERA] Not available ({e}). Serving placeholder.")
        # Serve a 1x1 grey JPEG placeholder when no camera is attached
        import base64, io
        placeholder = base64.b64decode(
            "/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDAAgGBgcGBQgHBwcJCQgKDBQNDAsLDBkSEw8U"
            "HRofHh0aHBwgJC4nICIsIxwcKDcpLDAxNDQ0Hyc5PTgyPC4zNDL/2wBDAQkJCQwLDBgN"
            "DRgyIRwhMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIyMjIy"
            "MjL/wAARCAABAAEDASIAAhEBAxEB/8QAFgABAQEAAAAAAAAAAAAAAAAABgUE/8QAIBAA"
            "AgIBBQEAAAAAAAAAAAAAAQIDBAUREiExQf/EABQBAQAAAAAAAAAAAAAAAAAAAAD/xAAU"
            "EQEAAAAAAAAAAAAAAAAAAAAA/9oADAMBAAIRAxEAPwCwXLjzqN1eUrJZFPUdqz2AAAB"
            "n/9k="
        )
        while True:
            yield b"--frame\r\nContent-Type: image/jpeg\r\n\r\n" + placeholder + b"\r\n"
            time.sleep(0.1)


# ── Flask routes ──────────────────────────────────────────────────────────────

@app.route("/")
def index():
    return render_template("dashboard.html")


@app.route("/stream")
def stream():
    return Response(
        get_camera_frames(),
        mimetype="multipart/x-mixed-replace; boundary=frame"
    )

# ── SocketIO events ───────────────────────────────────────────────────────────

@socketio.on("connect")
def on_connect():
    print("[WS] Browser connected")
    with state_lock:
        emit("sensor_data", sensor_state)


@socketio.on("pid_update")
def on_pid_update(data):
    """
    Expects: { axis: "roll"|"yaw"|"drive", kp: float, ki: float, kd: float }
    Forwards: "P,axis,kp,ki,kd\n" to ESP32
    """
    axis = data.get("axis", "roll")
    kp   = data.get("kp", 0.0)
    ki   = data.get("ki", 0.0)
    kd   = data.get("kd", 0.0)
    msg  = f"P,{axis},{kp},{ki},{kd}"
    print(f"[PID] {msg}")
    send_to_esp32(msg)


@socketio.on("drive_cmd")
def on_drive_cmd(data):
    """
    Expects: { vx: float, vz: float }
      vx = forward/back  (-1.0 to 1.0)
      vz = turn          (-1.0 to 1.0)
    Forwards: "D,vx,vz\n" to ESP32
    """
    vx = round(float(data.get("vx", 0.0)), 3)
    vz = round(float(data.get("vz", 0.0)), 3)
    send_to_esp32(f"D,{vx},{vz}")


# ── Main ──────────────────────────────────────────────────────────────────────

if __name__ == "__main__":
    # Start serial reader in background
    t = threading.Thread(target=serial_reader_thread, daemon=True)
    t.start()

    print("[SERVER] Starting RailRider dashboard on http://0.0.0.0:8080")
    socketio.run(app, host="0.0.0.0", port=8080, debug=False)
