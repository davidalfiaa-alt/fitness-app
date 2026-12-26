# Third-party notices

Release packages include the following third-party binaries, each under its own license.

| Component | Version | License | Source |
|---|---|---|---|
| OpenCV (`opencv_world`, `opencv_videoio_ffmpeg`) | 4.10.0 | Apache-2.0 (FFmpeg plugin: LGPL-2.1) | https://github.com/opencv/opencv |
| ONNX Runtime | 1.20.1 | MIT | https://github.com/microsoft/onnxruntime |

Used at build time only (not shipped): GoogleTest 1.15.2 (BSD-3-Clause).

## Model weights

The pose model is **not** included. Export it yourself (see `cpp/README.md`):
YOLOv8-pose by Ultralytics, licensed under AGPL-3.0 — https://github.com/ultralytics/ultralytics
