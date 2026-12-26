#pragma once

#include <optional>
#include <string>
#include <vector>

#include "exercise.hpp"
#include "geometry.hpp"
#include "pose.hpp"
#include "rep_counter.hpp"

struct Feedback {
    int reps = 0;
    std::string repMsg;          // result of the last rep, or the exercise's start message
    std::string live;            // instant form warning, empty if form is fine
    std::optional<float> angle;  // smoothed rep angle this frame, if it could be measured
};

// Pose in, coaching feedback out, for one exercise.
// Each frame: pick the body side facing the camera, measure the rep angle (skipping the frame
// if its keypoints are unreliable), smooth it, count reps and check the form rules.
class RepEngine {
public:
    explicit RepEngine(Exercise exercise, float minConf = 0.5f, float smoothing = 0.4f);

    Feedback update(const std::optional<Pose>& pose);

    const Feedback& current() const { return fb_; }
    const Exercise& exercise() const { return ex_; }

private:
    Exercise ex_;
    float minConf_;
    RepCounter counter_;
    Ema repEma_;
    std::vector<Ema> ruleEma_;  // one per form rule
    Feedback fb_;
};

// Value of a measurement on one side of the body, or nullopt if a keypoint is below minConf.
std::optional<float> measure(const Pose& pose, const Measure& m, Side side, float minConf);

// The side whose keypoints for `angle` are seen with more confidence (ties go to the left).
Side facingSide(const Pose& pose, const JointAngle& angle);
