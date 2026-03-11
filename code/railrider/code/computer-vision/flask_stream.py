import cv2
import numpy as np
from picamera2 import Picamera2
import time
from flask import Flask, Response

app = Flask(__name__)

# Initialize Picamera2
picam2 = Picamera2()
picam2.start()
time.sleep(2)  # Allow camera to warm up

# Load the ArUco dictionary and parameters
aruco_dict = cv2.aruco.getPredefinedDictionary(cv2.aruco.DICT_4X4_50)
parameters = cv2.aruco.DetectorParameters()
detector = cv2.aruco.ArucoDetector(aruco_dict, parameters)

def gen_frames():
    while True:
        frame = picam2.capture_array()
        frame = cv2.cvtColor(frame, cv2.COLOR_RGB2BGR)
        gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
        corners, ids, rejected = detector.detectMarkers(gray)

        if ids is not None:
            for marker_corners, marker_id in zip(corners, ids):
                pts = marker_corners[0].astype(int)
                cv2.polylines(frame, [pts], isClosed=True, color=(0,255,0), thickness=2)
                # Optionally, put the marker ID near the bounding box
                cv2.putText(frame, str(marker_id[0]), tuple(pts[0]), cv2.FONT_HERSHEY_SIMPLEX, 0.7, (0,0,255), 2)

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
        <img src="/video_feed" width="640" height="480">
    </body>
    </html>
    '''

if __name__ == '__main__':
    try:
        app.run(host='0.0.0.0', port=5000, debug=False, threaded=True)
    finally:
        picam2.close()