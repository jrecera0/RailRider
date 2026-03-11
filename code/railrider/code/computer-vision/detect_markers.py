import cv2
import numpy as np
from picamera2 import Picamera2
import time

# Initialize Picamera2
picam2 = Picamera2()
picam2.start()
time.sleep(2)  # Allow camera to warm up

# Load the ArUco dictionary and parameters
aruco_dict = cv2.aruco.getPredefinedDictionary(cv2.aruco.DICT_4X4_50)
parameters = cv2.aruco.DetectorParameters()
detector = cv2.aruco.ArucoDetector(aruco_dict, parameters)

print("Press Ctrl+C to exit.")

try:
    while True:
        frame = picam2.capture_array()
        # Picamera2 returns RGB, OpenCV expects BGR
        frame = cv2.cvtColor(frame, cv2.COLOR_RGB2BGR)
        gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
        corners, ids, rejected = detector.detectMarkers(gray)

        if ids is not None:
            for marker_corners, marker_id in zip(corners, ids):
                pts = marker_corners[0].astype(int)
                print(f"Marker ID: {marker_id[0]}, Bounding Box: {pts.tolist()}")

except KeyboardInterrupt:
    print("Exiting...")

finally:
    picam2.close()