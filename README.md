# Fitness Vision Engine — real-time squat coach

[![CI](https://github.com/davidalfiaa-alt/fitness-vision-engine/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/davidalfiaa-alt/fitness-vision-engine/actions/workflows/ci.yml)
[![CodeQL](https://github.com/davidalfiaa-alt/fitness-vision-engine/actions/workflows/codeql.yml/badge.svg?branch=main)](https://github.com/davidalfiaa-alt/fitness-vision-engine/actions/workflows/codeql.yml)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Camera → pose estimation → joint angles → rep counting + form feedback.

Two implementations of the same pipeline:

| | Stack | Notes |
|---|---|---|
| [`squat_coach.py`](squat_coach.py) | Python, MediaPipe Pose, OpenCV | Prototype — quick to run and tweak |
| [`cpp/`](cpp/) | C++17, ONNX Runtime (YOLOv8-pose), OpenCV, CMake | Multithreaded real-time engine: capture / inference / render threads joined by bounded frame queues |

```
[capture thread] --frames(cap 1)--> [inference thread] --results(cap 2)--> [main: render]
  cv::VideoCapture                    ONNX Runtime YOLOv8-pose              OpenCV HighGUI
                                      + angles, EMA, rep state machine
```

## Python prototype

```bash
pip install -r requirements.txt
python squat_coach.py               # webcam 0
python squat_coach.py --src squat.mp4
```

Film from the side, with your whole body in frame.

## C++ engine

See [`cpp/README.md`](cpp/README.md) for exporting the model, the one-command build and the unit tests.
Model weights and third-party SDKs are not committed.

## Development

Every pull request runs CI: clang-format, ruff, build + unit tests on Linux (GCC) and Windows (MSVC),
the tests again under AddressSanitizer/UBSan and ThreadSanitizer, a coverage report, and CodeQL security scanning.
Pushing a version tag builds, tests and publishes a Windows release package.
See [CONTRIBUTING.md](CONTRIBUTING.md).

Related: **ApiBridge** — the ASP.NET Core WebSocket API that connects the mobile app to this engine.
