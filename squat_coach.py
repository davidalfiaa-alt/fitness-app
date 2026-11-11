"""Real-time squat coach: camera -> pose estimation -> joint angles -> rep counting + form feedback.

Run:  python squat_coach.py              (webcam 0)
      python squat_coach.py --src video.mp4
Film from the SIDE, whole body in frame.
"""
import argparse
import time

import cv2
import numpy as np
import mediapipe as mp

mp_pose = mp.solutions.pose
mp_draw = mp.solutions.drawing_utils
L = mp_pose.PoseLandmark


def angle(a, b, c):
    """Angle at joint b (degrees) formed by points a-b-c."""
    ba, bc = a - b, c - b
    cos = np.dot(ba, bc) / (np.linalg.norm(ba) * np.linalg.norm(bc) + 1e-6)
    return float(np.degrees(np.arccos(np.clip(cos, -1.0, 1.0))))


def lean_from_vertical(hip, shoulder):
    """Torso angle from vertical (0 = upright). Image y grows downward."""
    v = shoulder - hip
    return float(np.degrees(np.arctan2(abs(v[0]), -v[1])))


class EMA:
    """Exponential moving average - kills keypoint jitter so thresholds don't flicker."""

    def __init__(self, alpha=0.4):
        self.alpha, self.v = alpha, None

    def __call__(self, x):
        self.v = x if self.v is None else self.alpha * x + (1 - self.alpha) * self.v
        return self.v


class SquatCounter:
    # Two thresholds (hysteresis) so noise around one value can't double-count a rep.
    DOWN_T, UP_T = 110, 160
    DEPTH_OK = 95        # knee angle at bottom must reach this
    MAX_LEAN = 45        # torso lean warning

    def __init__(self):
        self.state, self.reps, self.min_knee = "up", 0, 180.0
        self.rep_msg = "Start squatting"

    def update(self, knee, lean):
        self.min_knee = min(self.min_knee, knee)
        if self.state == "up" and knee < self.DOWN_T:
            self.state = "down"
        elif self.state == "down" and knee > self.UP_T:
            self.state = "up"
            self.reps += 1
            self.rep_msg = "Good rep!" if self.min_knee <= self.DEPTH_OK else "Go deeper"
            self.min_knee = 180.0
        live = "Chest up!" if lean > self.MAX_LEAN else ""
        return live


def point(lms, idx, w, h):
    lm = lms[idx]
    return np.array([lm.x * w, lm.y * h]), lm.visibility


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--src", default="0", help="camera index or video path")
    args = ap.parse_args()
    cap = cv2.VideoCapture(int(args.src) if args.src.isdigit() else args.src)

    counter, knee_f, lean_f = SquatCounter(), EMA(), EMA()
    prev = time.perf_counter()

    with mp_pose.Pose(model_complexity=1, min_detection_confidence=0.5,
                      min_tracking_confidence=0.5) as pose:
        while True:
            ok, frame = cap.read()
            if not ok:
                break
            h, w = frame.shape[:2]
            res = pose.process(cv2.cvtColor(frame, cv2.COLOR_BGR2RGB))
            live = ""

            if res.pose_landmarks:
                lms = res.pose_landmarks.landmark
                # Use whichever side faces the camera (higher visibility).
                left_vis = lms[L.LEFT_KNEE].visibility + lms[L.LEFT_HIP].visibility
                right_vis = lms[L.RIGHT_KNEE].visibility + lms[L.RIGHT_HIP].visibility
                s = "LEFT" if left_vis >= right_vis else "RIGHT"
                sh, _ = point(lms, L[f"{s}_SHOULDER"], w, h)
                hip, _ = point(lms, L[f"{s}_HIP"], w, h)
                knee, kv = point(lms, L[f"{s}_KNEE"], w, h)
                ank, _ = point(lms, L[f"{s}_ANKLE"], w, h)

                if kv > 0.5:
                    k = knee_f(angle(hip, knee, ank))
                    lean = lean_f(lean_from_vertical(hip, sh))
                    live = counter.update(k, lean)
                    cv2.putText(frame, f"{int(k)}", tuple(knee.astype(int) + 10),
                                cv2.FONT_HERSHEY_SIMPLEX, 0.8, (255, 255, 255), 2)
                mp_draw.draw_landmarks(frame, res.pose_landmarks, mp_pose.POSE_CONNECTIONS)

            now = time.perf_counter()
            fps, prev = 1.0 / (now - prev), now

            cv2.rectangle(frame, (0, 0), (w, 90), (0, 0, 0), -1)
            cv2.putText(frame, f"Reps: {counter.reps}", (15, 40),
                        cv2.FONT_HERSHEY_SIMPLEX, 1.2, (0, 255, 0), 3)
            cv2.putText(frame, counter.rep_msg, (15, 78),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.8, (255, 255, 255), 2)
            cv2.putText(frame, f"{fps:.0f} FPS", (w - 120, 40),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.8, (200, 200, 200), 2)
            if live:
                cv2.putText(frame, live, (w // 2 - 100, h - 30),
                            cv2.FONT_HERSHEY_SIMPLEX, 1.2, (0, 0, 255), 3)

            cv2.imshow("Fitness App - Squat Coach", frame)
            if cv2.waitKey(1) & 0xFF == ord("q"):
                break

    cap.release()
    cv2.destroyAllWindows()


if __name__ == "__main__":
    main()
