#pragma once

#include <array>

#include <opencv2/core.hpp>

struct Keypoint {
    cv::Point2f pt;
    float conf;
};

// COCO-17 keypoint order used by YOLOv8-pose. Left/right pairs are adjacent: left is odd, right = left + 1.
// clang-format off
enum Kp {
    Nose = 0,
    LEye = 1, REye = 2,
    LEar = 3, REar = 4,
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

enum class Side { Left, Right };

// The same body part on the other side (LKnee <-> RKnee). The nose has no pair.
constexpr Kp mirror(Kp k) {
    if (k == Nose) return k;
    return static_cast<Kp>(k % 2 == 1 ? k + 1 : k - 1);
}

// Keypoints are named by their left-side part; this picks the requested side.
constexpr Kp onSide(Kp leftName, Side side) { return side == Side::Left ? leftName : mirror(leftName); }
