"""
RailRider Pi Webserver
Flask + Flask-SocketIO + picamera2 + ArUco vision

Routes:
  GET  /           → dashboard HTML
  GET  /stream     → MJPEG camera feed (annotated with ArUco detections)
  WS   sensor_data    → live IMU/encoder data pushed to browser (~20Hz)
  WS   obstacle_data  → ArUco detection events pushed to browser
  WS   pid_update     → browser sends new kP/kI/kD → forwarded to ESP32
"""

import threading
import time
import serial

from flask import Flask, render_template, Response
from flask_socketio import SocketIO, emit

import vision  # vision.py in same directory

# ── Config ────────────────────────────────────────────────────────────────────
SERIAL_PORT = "/dev/ttyS0"   # change to /dev/ttyAMA0 if needed
SERIAL_BAUD = 115200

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
    global serial_conn
    try:
        serial_conn = serial.Serial(SERIAL_PORT, SERIAL_BAUD, timeout=0.1)
        print(f"[SERIAL] Connected on {SERIAL_PORT} @ {SERIAL_BAUD}")
        return serial_conn
    except serial.SerialException as e:
        print(f"[SERIAL] Could not open {SERIAL_PORT}: {e}")
        print("[SERIAL] Running in demo mode.")
        return None


def parse_sensor_line(line: str):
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
    conn = open_serial()
    while True:
        if conn is None:
            import math
            t = time.time()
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
            time.sleep(0.05)
            continue

        try:
            raw  = conn.readline().decode("utf-8", errors="ignore")
            data = parse_sensor_line(raw)
            if data:
                with state_lock:
                    sensor_state.update(data)
                socketio.emit("sensor_data", data)
        except serial.SerialException:
            print("[SERIAL] Lost connection. Retrying in 3s...")
            conn = None
            time.sleep(3)
            conn = open_serial()


def send_to_esp32(message: str):
    if serial_conn and serial_conn.is_open:
        try:
            serial_conn.write((message + "\n").encode("utf-8"))
        except serial.SerialException as e:
            print(f"[SERIAL] Write error: {e}")
    else:
        print(f"[SERIAL] (demo) would send: {message}")

# ── Camera stream — serves annotated frames from vision thread ─────────────────

def generate_frames():
    """Yield annotated MJPEG frames from the vision thread."""
    while True:
        with vision.frame_lock:
            frame = vision.latest_frame

        if frame is None:
            time.sleep(0.02)
            continue

        yield (
            b"--frame\r\n"
            b"Content-Type: image/jpeg\r\n\r\n"
            + frame
            + b"\r\n"
        )
        time.sleep(0.033)   # ~30 FPS cap

# ── Flask routes ──────────────────────────────────────────────────────────────

@app.route("/")
def index():
    return render_template("dashboard.html")


@app.route("/stream")
def stream():
    return Response(
        generate_frames(),
        mimetype="multipart/x-mixed-replace; boundary=frame"
    )

# ── SocketIO events ───────────────────────────────────────────────────────────

@socketio.on("connect")
def on_connect():
    print("[WS] Browser connected")
    with state_lock:
        emit("sensor_data", sensor_state)
    with vision.detection_lock:
        emit("obstacle_data", {
            "detections": vision.latest_detections,
            "count":      len(vision.latest_detections),
        })
    emit("dropoff_data", {
    "detected": False,
    "edge_y": 0,
    "confidence": 0.0
    # "method": "NONE",
    })

@socketio.on("pid_update")
def on_pid_update(data):
    axis = data.get("axis", "roll")
    kp   = data.get("kp", 0.0)
    ki   = data.get("ki", 0.0)
    kd   = data.get("kd", 0.0)
    msg  = f"P,{axis},{kp},{ki},{kd}"
    print(f"[PID] {msg}")
    send_to_esp32(msg)


@socketio.on("drive_cmd")
def on_drive_cmd(data):
    vx = round(float(data.get("vx", 0.0)), 3)
    vz = round(float(data.get("vz", 0.0)), 3)
    send_to_esp32(f"D,{vx},{vz}")

# ── Main ──────────────────────────────────────────────────────────────────────

if __name__ == "__main__":
    # Serial bridge thread
    threading.Thread(target=serial_reader_thread, daemon=True).start()

    # Vision thread — passes socketio so it can emit obstacle events
    threading.Thread(
        target=vision.vision_thread,
        args=(socketio,),
        daemon=True
    ).start()

    print("[SERVER] Starting RailRider dashboard on http://0.0.0.0:8080")
    socketio.run(app, host="0.0.0.0", port=8080, debug=False)
