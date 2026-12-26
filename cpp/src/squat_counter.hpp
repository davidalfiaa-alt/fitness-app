#pragma once

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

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

struct Feedback {
    int reps = 0;
    std::string repMsg = "Start squatting";
    std::string live;  // instant warning, empty if form is fine
};

class SquatCounter {
public:
    // Two thresholds (hysteresis) so noise around one value can't double-count a rep.
    static constexpr float kDown = 110, kUp = 160;
    static constexpr float kDepthOk = 95;  // knee angle at bottom must reach this
    static constexpr float kMaxLean = 45;

    Feedback update(float knee, float lean) {
        minKnee_ = std::min(minKnee_, knee);
        if (!down_ && knee < kDown) {
            down_ = true;
        } else if (down_ && knee > kUp) {
            down_ = false;
            ++fb_.reps;
            fb_.repMsg = minKnee_ <= kDepthOk ? "Good rep!" : "Go deeper";
            minKnee_ = 180;
        }
        fb_.live = lean > kMaxLean ? "Chest up!" : "";
        return fb_;
    }

    Feedback current() const { return fb_; }

private:
    bool down_ = false;
    float minKnee_ = 180;
    Feedback fb_;
};
