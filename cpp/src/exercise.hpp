#pragma once

#include <limits>
#include <string>
#include <variant>
#include <vector>

#include "pose.hpp"

// Exercises are data, not code: a rep is one joint angle moving through phases, and form
// rules are measurements with an allowed range. Keypoints are named by their left-side part;
// the engine mirrors them for whichever side faces the camera.

// Angle at joint b formed by a-b-c (e.g. hip-knee-ankle = knee angle).
struct JointAngle {
    Kp a, b, c;
};

// Tilt of the segment from -> to away from vertical, 0 = upright (e.g. hip -> shoulder = torso lean).
struct SegmentTilt {
    Kp from, to;
};

using Measure = std::variant<JointAngle, SegmentTilt>;

// A rep moves the angle from `start` past `turn` and back past `start`.
// start > turn: the angle closes first (squat knee 170 -> 90 -> 170).
// start < turn: it opens first (shoulder press elbow 80 -> 170 -> 80).
// The gap between start and turn is hysteresis: noise around one threshold can't count a rep.
struct RepPhases {
    float start;      // back past this = rep complete
    float turn;       // past this = turned around, halfway
    float goodDepth;  // the turn must reach this for a full-range rep
};

// Live warning while the measurement is outside [min, max].
struct FormRule {
    Measure measure;
    float min = -std::numeric_limits<float>::infinity();
    float max = std::numeric_limits<float>::infinity();
    std::string message;
};

struct Exercise {
    std::string name;
    std::string angleLabel;  // shown next to the live angle, e.g. "knee"
    JointAngle repAngle;
    RepPhases phases;
    std::vector<FormRule> rules;
    std::string startMsg;    // shown before the first rep
    std::string shallowMsg;  // shown after a rep that didn't reach goodDepth
};

namespace exercises {
Exercise squat();
}  // namespace exercises
