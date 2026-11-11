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

## 2. Dependencies (Windows)
- **Visual Studio 2022** with "Desktop development with C++" (gives MSVC + CMake)
- **OpenCV**: download the Windows release from opencv.org, extract to `C:\opencv`,
  add `C:\opencv\build\x64\vc16\bin` to PATH
- **ONNX Runtime**: download `onnxruntime-win-x64-<ver>.zip` from github.com/microsoft/onnxruntime/releases,
  extract to `C:\onnxruntime`

## 3. Build & run
```
cmake -B build -DOpenCV_DIR=C:/opencv/build -DONNXRUNTIME_DIR=C:/onnxruntime
cmake --build build --config Release
build\Release\fitness_app.exe yolov8n-pose.onnx          # webcam
build\Release\fitness_app.exe yolov8n-pose.onnx squat.mp4
```

## Next steps (week 3)
- [ ] Preallocated input buffer instead of `blobFromImage` per frame
- [ ] Per-stage latency log -> CSV, report p50/p95
- [ ] Input size 320 vs 640: accuracy vs latency
- [ ] GPU / DirectML execution provider
- [ ] Handle "person left frame" + low-confidence states
- [ ] Unit tests for `angleDeg` and `SquatCounter` (feed synthetic angle sequences)
- [ ] Second exercise via an `Exercise` interface (push-up)
