#pragma once

#include <algorithm>
#include <string>

#include "geometry.hpp"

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
