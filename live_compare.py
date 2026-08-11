import cv2
import mediapipe as mp
import math
import pygame
import time

# ---------------- LOAD ALICE REFERENCE ---------------- #

alice_frames = []

with open("Alice_moves.txt", "r") as f:

    for line in f:

        joints = []

        points = line.strip().split()

        for p in points:

            x, y = map(float, p.split(","))

            joints.append((x, y))

        alice_frames.append(joints)

# ---------------- COUNTDOWN ---------------- #

print("Starting in 5 seconds...")
time.sleep(5)

# ---------------- MUSIC ---------------- #

pygame.mixer.init()
pygame.mixer.music.load("song.mp3")
pygame.mixer.music.play()

# ---------------- MEDIAPIPE ---------------- #

mp_pose = mp.solutions.pose
pose = mp_pose.Pose()

# ---------------- WEBCAM ---------------- #

cap = cv2.VideoCapture(0)

frame_index = 0

# Final similarity tracking
similarity_sum = 0
similarity_count = 0

print("Live comparison started.")
print("Press ESC to stop manually.")

# ---------------- MAIN LOOP ---------------- #

while True:

    ret, frame = cap.read()

    if not ret:
        print("Failed to access webcam.")
        break

    # Convert to RGB
    rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)

    # Pose detection
    results = pose.process(rgb)

    # If pose detected
    if results.pose_landmarks:

        bob_joints = []

        for lm in results.pose_landmarks.landmark:

            bob_joints.append((lm.x, lm.y))

            # Draw landmarks
            h, w, c = frame.shape

            cx = int(lm.x * w)
            cy = int(lm.y * h)

            cv2.circle(frame, (cx, cy), 5, (0,255,0), -1)

        # Prevent frame overflow
        if frame_index >= len(alice_frames):
            frame_index = len(alice_frames) - 1

        alice_joints = alice_frames[frame_index]

        total_dist = 0

        for i in range(len(bob_joints)):

            ax, ay = alice_joints[i]
            bx, by = bob_joints[i]

            dist = math.sqrt((ax - bx)**2 + (ay - by)**2)

            total_dist += dist

        avg_dist = total_dist / len(bob_joints)

        similarity = max(0, 100 - avg_dist * 100)

        # Store similarity for final score
        similarity_sum += similarity
        similarity_count += 1

        # Display realtime similarity
        cv2.putText(frame,
                    f"Similarity: {similarity:.2f}%",
                    (30, 60),
                    cv2.FONT_HERSHEY_SIMPLEX,
                    1.2,
                    (0,0,255),
                    3)

        frame_index += 1

    # Show webcam
    cv2.imshow("Live Dance Comparison", frame)

    # Keyboard input
    key = cv2.waitKey(1) & 0xFF

    # ESC key closes program
    if key == 27:
        print("Comparison stopped manually.")
        break

    # Auto stop after song ends
    if not pygame.mixer.music.get_busy():
        print("Song ended.")
        break

# ---------------- CLEANUP ---------------- #

cap.release()

cv2.destroyAllWindows()

pygame.mixer.quit()

# ---------------- FINAL RESULT ---------------- #

if similarity_count > 0:

    final_similarity = similarity_sum / similarity_count

    print(f"\nFINAL SIMILARITY: {final_similarity:.2f}%")

    if final_similarity >= 90:
        print("Excellent Performance!")

    elif final_similarity >= 75:
        print("Good Performance!")

    else:
        print("Needs Improvement.")

print("Live comparison completed.")
