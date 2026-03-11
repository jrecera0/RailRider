import cv2
import os

# Parameters
aruco_dict_type = cv2.aruco.DICT_4X4_50  # You can change this to other dictionaries
num_markers = 10                         # Number of markers to generate
marker_size = 200                        # Size of marker image in pixels
output_dir = "aruco_markers"             # Output directory

# Create output directory if it doesn't exist
os.makedirs(output_dir, exist_ok=True)

# Load the dictionary
aruco_dict = cv2.aruco.getPredefinedDictionary(aruco_dict_type)

for marker_id in range(num_markers):
    # Generate marker image
    marker_img = cv2.aruco.generateImageMarker(aruco_dict, marker_id, marker_size)
    # Save to file
    filename = os.path.join(output_dir, f"aruco_{marker_id}.png")
    cv2.imwrite(filename, marker_img)
    print(f"Saved {filename}")

print("Done generating ArUco markers.")