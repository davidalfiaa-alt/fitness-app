# Fitness App - C++ real-time squat coach

```
[capture thread] --frames(cap 1)--> [inference thread] --results(cap 2)--> [main: render]
  cv::VideoCapture                    ONNX Runtime YOLOv8-pose              OpenCV HighGUI
                                      + angles, EMA, rep state machine
```

## 1. Get the model
```
pip install ultralytics
yolo export model=yolov8n-pose.pt format=onnx imgsz=640
```
Produces `yolov8n-pose.onnx` with output `[1, 56, 8400]`.

## 2. Build & test

**Windows** (Visual Studio 2022 or newer with "Desktop development with C++", and 7-Zip):
```bat
cpp\build.bat
```
One command: downloads the pinned OpenCV and ONNX Runtime into `third_party/` (verified by SHA-256),
configures with the `windows` CMake preset, builds the app and the unit tests, and runs the tests.

**Linux**:
```bash
sudo apt-get install libopencv-dev ninja-build
bash scripts/fetch-deps.sh
cd cpp && cmake --preset linux && cmake --build --preset linux && ctest --preset linux
```

The logic (angles, smoothing, rep counting, frame queue) lives in the `fitness_core` library, which needs
neither a camera nor the model, so it is covered by unit tests in [`tests/`](tests/).

## 3. Run
```
build\windows\fitness_app.exe yolov8n-pose.onnx          # webcam
build\windows\fitness_app.exe yolov8n-pose.onnx squat.mp4
```

## Next steps
- [ ] Preallocated input buffer instead of `blobFromImage` per frame
- [ ] Per-stage latency log -> CSV, report p50/p95
- [ ] Input size 320 vs 640: accuracy vs latency
- [ ] GPU / DirectML execution provider
- [ ] Handle "person left frame" + low-confidence states
- [ ] Second exercise via an `Exercise` interface (push-up)
