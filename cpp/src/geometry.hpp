#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>

#include <opencv2/core.hpp>

// Angle at joint b (degrees) formed by points a-b-c.
inline float angleDeg(cv::Point2f a, cv::Point2f b, cv::Point2f c) {
    const cv::Point2f ba = a - b, bc = c - b;
    const float cosv = ba.dot(bc) / (std::hypot(ba.x, ba.y) * std::hypot(bc.x, bc.y) + 1e-6f);
    return std::acos(std::clamp(cosv, -1.f, 1.f)) * 180.f / std::numbers::pi_v<float>;
}

// Torso angle from vertical (0 = upright). Image y grows downward.
inline float leanFromVertical(cv::Point2f hip, cv::Point2f shoulder) {
    const cv::Point2f v = shoulder - hip;
    return std::atan2(std::abs(v.x), -v.y) * 180.f / std::numbers::pi_v<float>;
}

// Exponential moving average - kills keypoint jitter so thresholds don't flicker.
class Ema {
public:
    explicit Ema(float alpha = 0.4f) : alpha_(alpha) {}
    float operator()(float x) {
        // A plain flag instead of std::optional: GCC reports a false "maybe uninitialized"
        // for optional<float> in optimized builds (GCC bug 80635).
        v_ = primed_ ? alpha_ * x + (1 - alpha_) * v_ : x;
        primed_ = true;
        return v_;
    }

private:
    float alpha_;
    float v_ = 0;
    bool primed_ = false;
};
