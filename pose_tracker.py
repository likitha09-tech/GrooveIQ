import cv2
import mediapipe as mp
import pygame

# ---------------- MUSIC SETUP ---------------- #

pygame.mixer.init()
pygame.mixer.music.load("song.mp3")
pygame.mixer.music.play()

# ---------------- MEDIAPIPE SETUP ---------------- #

mp_pose = mp.solutions.pose
pose = mp_pose.Pose()

# ---------------- OUTPUT FILE ---------------- #

outfile = open("Alice_moves.txt", "w")

# ---------------- WEBCAM ---------------- #

cap = cv2.VideoCapture(0)


print("Recording started...")
print("Press ESC to stop manually.")

# ---------------- MAIN LOOP ---------------- #

while True:

    ret, frame = cap.read()

    if not ret:
        print("Failed to access webcam.")
        break

    # Convert frame to RGB
    rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)

    # Detect pose
    results = pose.process(rgb)

    # If pose detected
    if results.pose_landmarks:

        frame_data = []

        for lm in results.pose_landmarks.landmark:

            # Save coordinates
            frame_data.append(f"{lm.x:.4f},{lm.y:.4f}")

            # Draw landmark points
            h, w, c = frame.shape

            cx = int(lm.x * w)
            cy = int(lm.y * h)

            cv2.circle(frame, (cx, cy), 5, (0,255,0), -1)

        # Save one frame per line
        outfile.write(" ".join(frame_data) + "\n")

    # Show webcam window
    cv2.imshow("Alice Dance Recording", frame)

    # Keyboard input
    key = cv2.waitKey(1) & 0xFF

    # ESC key stops recording
    if key == 27:
        print("Recording stopped manually.")
        break

    # Automatically stop after song ends
    if not pygame.mixer.music.get_busy():
        print("Song ended.")
        break

# ---------------- CLEANUP ---------------- #

outfile.close()

cap.release()

cv2.destroyAllWindows()

pygame.mixer.quit()

print("Dance recording saved successfully.")