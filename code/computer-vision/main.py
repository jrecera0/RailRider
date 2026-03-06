import cv2
import numpy as np
import serial
from picamera2 import Picamera2
import time
from flask import Flask, Response

app = Flask(__name__)

# Initialize Picamera2
picam2 = Picamera2()
picam2.preview_configuration.main.size = (1536, 864)
picam2.start()
time.sleep(2)  # Allow camera to warm up

# Initialize UART
uart = serial.Serial('/dev/serial0', 9600, timeout=1)

# Load the ArUco dictionary and parameters
aruco_dict = cv2.aruco.getPredefinedDictionary(cv2.aruco.DICT_4X4_50)
parameters = cv2.aruco.DetectorParameters()
detector = cv2.aruco.ArucoDetector(aruco_dict, parameters)

def gen_frames():
    frame_w, frame_h = 1536, 864
    while True:
        frame = picam2.capture_array()
        frame = cv2.cvtColor(frame, cv2.COLOR_RGB2BGR)
        gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
        corners, ids, rejected = detector.detectMarkers(gray)

        sent = False
        if ids is not None:
            for marker_corners, marker_id in zip(corners, ids):
                pts = marker_corners[0].astype(int)
                cv2.polylines(frame, [pts], isClosed=True, color=(0,255,0), thickness=2)
                cv2.putText(frame, str(marker_id[0]), tuple(pts[0]), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0,0,255), 2)
                # Bounding box
                bbox_x, bbox_y = pts[0][0], pts[0][1]
                bbox_w = max(pts[:,0]) - min(pts[:,0])
                bbox_h = max(pts[:,1]) - min(pts[:,1])
                msg = f"{frame.shape[1]},{frame.shape[0]},{bbox_x},{bbox_y},{bbox_w},{bbox_h}\n"
                uart.write(msg.encode('utf-8'))
                sent = True
                break
                # pts = marker_corners[0].astype(int)
                # cv2.polylines(frame, [pts], isClosed=True, color=(0,255,0), thickness=2)
                # # Optionally, put the marker ID near the bounding box
                # cv2.putText(frame, str(marker_id[0]), tuple(pts[0]), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0,0,255), 2)
        if not sent:
            uart.write(b"-1, -1, -1, -1, -1, -1\n")

        # Encode frame as JPEG
        ret, buffer = cv2.imencode('.jpg', frame)
        frame_bytes = buffer.tobytes()
        yield (b'--frame\r\n'
               b'Content-Type: image/jpeg\r\n\r\n' + frame_bytes + b'\r\n')

@app.route('/video_feed')
def video_feed():
    return Response(gen_frames(), mimetype='multipart/x-mixed-replace; boundary=frame')

@app.route('/')
def index():
    return '''
    <html>
    <head>
        <title>ArUco Marker Detection</title>
    </head>
    <body>
        <h1>ArUco Marker Detection Stream</h1>
        <img src="/video_feed" width="1536" height="864">
    </body>
    </html>
    '''

if __name__ == '__main__':
    try:
        app.run(host='0.0.0.0', port=5000, debug=False, threaded=True)
    finally:
        picam2.close()
        uart.close()
