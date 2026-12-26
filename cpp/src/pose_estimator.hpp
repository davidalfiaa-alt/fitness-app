#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include <onnxruntime_cxx_api.h>
#include <opencv2/core.hpp>

#include "pose.hpp"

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
