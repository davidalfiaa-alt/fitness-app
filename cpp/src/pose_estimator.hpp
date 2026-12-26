#pragma once

#include <array>
#include <filesystem>
#include <optional>
#include <string>

#include <onnxruntime_cxx_api.h>
#include <opencv2/core.hpp>

struct Keypoint {
    cv::Point2f pt;
    float conf;
};

// COCO-17 keypoint order used by YOLOv8-pose.
// clang-format off
enum Kp {
    Nose = 0,
    LShoulder = 5, RShoulder = 6,
    LElbow = 7, RElbow = 8,
    LWrist = 9, RWrist = 10,
    LHip = 11, RHip = 12,
    LKnee = 13, RKnee = 14,
    LAnkle = 15, RAnkle = 16,
};
// clang-format on

struct Pose {
    float score;
    cv::Rect2f box;
    std::array<Keypoint, 17> kps;
};

// Wraps an ONNX Runtime session running a YOLOv8-pose model.
// Single-person: returns the highest-scoring detection, so no NMS is needed.
class PoseEstimator {
public:
    explicit PoseEstimator(const std::filesystem::path& modelPath, int inputSize = 640, int threads = 4);

    std::optional<Pose> detect(const cv::Mat& bgr, float minScore = 0.5f);

private:
    Ort::Env env_;  // must be declared before session_
    Ort::Session session_{nullptr};
    std::string inName_, outName_;
    int size_;
};
