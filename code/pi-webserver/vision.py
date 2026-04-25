"""
RailRider Vision System
Runs ArUco tag detection in a background thread.
Annotates frames with bounding boxes and emits detection events via WebSocket.

Detection state is shared via module-level variables so app.py can
read the latest annotated frame and detection list at any time.
"""

import threading
import time
import cv2
import numpy as np

# ── Config ────────────────────────────────────────────────────────────────────
ARUCO_DICT      = cv2.aruco.DICT_4X4_50
CAMERA_WIDTH    = 640
CAMERA_HEIGHT   = 480

# Distance estimate thresholds (bbox area as fraction of frame)
# Tune these based on your physical tag size and camera FOV
DIST_CLOSE      = 0.10   # bbox > 10% of frame → CLOSE (red)
DIST_MEDIUM     = 0.03   # bbox > 3%  of frame → MEDIUM (amber)
                          # below 3% → FAR (green)

# ── Shared state (read by app.py) ─────────────────────────────────────────────
latest_frame    = None        # annotated JPEG bytes — served to /stream
latest_detections = []        # list of detection dicts for WebSocket
frame_lock      = threading.Lock()
detection_lock  = threading.Lock()

# ── ArUco setup ───────────────────────────────────────────────────────────────
aruco_dict   = cv2.aruco.getPredefinedDictionary(ARUCO_DICT)
aruco_params = cv2.aruco.DetectorParameters()
detector     = cv2.aruco.ArucoDetector(aruco_dict, aruco_params)


def _distance_label(area_ratio: float) -> tuple:
    """Returns (label, BGR color) based on bbox area ratio."""
    if area_ratio >= DIST_CLOSE:
        return "CLOSE",  (0, 0, 255)    # red
    elif area_ratio >= DIST_MEDIUM:
        return "MEDIUM", (0, 165, 255)  # amber
    else:
        return "FAR",    (0, 200, 80)   # green


def _annotate_frame(frame: np.ndarray, corners, ids) -> np.ndarray:
    """Draw bounding boxes, tag IDs, and distance labels on frame."""
    h, w = frame.shape[:2]
    frame_area = w * h

    detections = []

    if ids is not None:
        for i, corner in enumerate(corners):
            pts = corner[0].astype(int)
            tag_id = int(ids[i][0])

            # Bounding box
            x_coords = pts[:, 0]
            y_coords = pts[:, 1]
            x1, y1 = int(x_coords.min()), int(y_coords.min())
            x2, y2 = int(x_coords.max()), int(y_coords.max())

            # Distance estimate
            bbox_area  = (x2 - x1) * (y2 - y1)
            area_ratio = bbox_area / frame_area
            label, color = _distance_label(area_ratio)

            # Draw filled polygon outline
            cv2.polylines(frame, [pts], isClosed=True, color=color, thickness=2)

            # Corner dots
            for pt in pts:
                cv2.circle(frame, tuple(pt), 4, color, -1)

            # Label background + text
            text     = f"ID:{tag_id} {label}"
            font     = cv2.FONT_HERSHEY_SIMPLEX
            scale    = 0.55
            thick    = 2
            (tw, th), _ = cv2.getTextSize(text, font, scale, thick)
            cv2.rectangle(frame, (x1, y1 - th - 8), (x1 + tw + 4, y1), color, -1)
            cv2.putText(frame, text, (x1 + 2, y1 - 4),
                        font, scale, (0, 0, 0), thick, cv2.LINE_AA)

            # Center crosshair
            cx = int((x1 + x2) / 2)
            cy = int((y1 + y2) / 2)
            cv2.drawMarker(frame, (cx, cy), color,
                           cv2.MARKER_CROSS, 12, 1, cv2.LINE_AA)

            detections.append({
                "id":         tag_id,
                "distance":   label,
                "area_ratio": round(area_ratio, 4),
                "bbox":       [x1, y1, x2, y2],
                "center":     [cx, cy],
            })

    # HUD — detection count
    hud = f"Tags: {len(detections)}"
    cv2.putText(frame, hud, (10, 22),
                cv2.FONT_HERSHEY_SIMPLEX, 0.6, (255, 255, 255), 1, cv2.LINE_AA)

    return frame, detections

# ── Drop-off thresholds ─────────────────────────────────────────
DROPOFF_ROI_RATIO     = 0.30
CANNY_LOW             = 50
CANNY_HIGH            = 150
CONTOUR_WIDTH_THRESH  = 0.30
CONTOUR_ASPECT_THRESH = 5.0
DROPOFF_COOLDOWN      = 0.5

def detect_dropoff(frame):
    """
    Detect drop-offs using contour analysis.
    Returns (is_dropoff, edge_y, width_ratio, method).
    """
    h, w = frame.shape[:2]
    roi_y = int(h * (1 - DROPOFF_ROI_RATIO))
    roi = frame[roi_y:, :]

    gray = cv2.cvtColor(roi, cv2.COLOR_BGR2GRAY)
    blurred = cv2.GaussianBlur(gray, (5, 5), 0)
    edges = cv2.Canny(blurred, CANNY_LOW, CANNY_HIGH)

    contours, _ = cv2.findContours(edges, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)

    best_contour = None
    best_width_ratio = 0.0

    for c in contours:
        x, y, cw, ch = cv2.boundingRect(c)
        width_ratio = cw / w
        aspect_ratio = cw / max(ch, 1)

        if width_ratio > CONTOUR_WIDTH_THRESH and aspect_ratio > CONTOUR_ASPECT_THRESH:
            if width_ratio > best_width_ratio:
                best_width_ratio = width_ratio
                best_contour = (x, y, cw, ch)

    if best_contour is not None:
        x, y, cw, ch = best_contour
        return True, roi_y + y, best_width_ratio, "CONTOUR"

    return False, roi_y, 0.0, "NONE"

def vision_thread(socketio_instance):
    """
    Background thread — captures frames, runs ArUco detection,
    updates shared state, emits WebSocket events on detection changes.
    """
    global latest_frame, latest_detections

    try:
        from picamera2 import Picamera2
        cam = Picamera2()
        config = cam.create_preview_configuration(
            main={"size": (CAMERA_WIDTH, CAMERA_HEIGHT), "format": "RGB888"}
        )
        cam.configure(config)
        cam.start()
        print("[VISION] Picamera2 started.")
        use_picamera = True
    except Exception as e:
        print(f"[VISION] Picamera2 not available ({e}), trying cv2.VideoCapture...")
        cap = cv2.VideoCapture(0)
        cap.set(cv2.CAP_PROP_FRAME_WIDTH,  CAMERA_WIDTH)
        cap.set(cv2.CAP_PROP_FRAME_HEIGHT, CAMERA_HEIGHT)
        use_picamera = False

    prev_ids = set()
    last_dropoff_time = 0
    
    while True:
        try:
            # ── Capture frame ────────────────────────────────────────────
            if use_picamera:
                rgb = cam.capture_array()
                bgr = rgb
            else:
                ret, bgr = cap.read()
                if not ret:
                    time.sleep(0.05)
                    continue

            # ── Detect ArUco tags ────────────────────────────────────────
            gray = cv2.cvtColor(bgr, cv2.COLOR_BGR2GRAY)
            corners, ids, _ = detector.detectMarkers(gray)            

            # ── Drop-off detection ──────────────────────────────────────
            # is_dropoff, edge_y, density = detect_dropoff(bgr)
            is_dropoff, edge_y, confidence, method = detect_dropoff(bgr)



            # ── DEBUG: draw ROI boundary + density readout always ────────
            h, w = bgr.shape[:2]
            roi_y = int(h * (1 - DROPOFF_ROI_RATIO))
            cv2.line(bgr, (0, roi_y), (w, roi_y), (255, 255, 0), 1)
            cv2.putText(bgr, f"ROI  conf:{confidence:.3f} [{method}]", (10, roi_y - 6),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 0), 1)

            if is_dropoff:
                cv2.line(bgr, (0, edge_y), (w, edge_y), (0, 0, 255), 3)
                cv2.putText(bgr, f"DROP-OFF [{method}] {confidence:.3f}",
                            (20, edge_y - 10),
                            cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0, 0, 255), 2)

            if is_dropoff and (time.time() - last_dropoff_time > DROPOFF_COOLDOWN):
                last_dropoff_time = time.time()
                socketio_instance.emit("dropoff_data", {
                    "detected": True,
                    "edge_y": edge_y,
                    "confidence": round(confidence, 3),
                    "method": method,
                    "timestamp": time.time(),
            })

            # ── Annotate frame ───────────────────────────────────────────
            annotated, detections = _annotate_frame(bgr, corners, ids)

            # ── Encode to JPEG ───────────────────────────────────────────
            _, buf = cv2.imencode(".jpg", annotated,
                                  [cv2.IMWRITE_JPEG_QUALITY, 70])
            jpeg_bytes = buf.tobytes()

            with frame_lock:
                latest_frame = jpeg_bytes

            # ── Emit WebSocket event if detections changed ───────────────
            current_ids = {d["id"] for d in detections}
            if current_ids != prev_ids or detections:
                with detection_lock:
                    latest_detections = detections
                socketio_instance.emit("obstacle_data", {
                    "detections": detections,
                    "count":      len(detections),
                    "timestamp":  time.time(),
                })
            prev_ids = current_ids

        except Exception as e:
            print(f"[VISION] Error: {e}")
            time.sleep(0.1)