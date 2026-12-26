#pragma once

#include <algorithm>

#include "exercise.hpp"

// Counts reps of one joint angle through RepPhases. Works in both directions:
// "further" means smaller for a closing movement and larger for an opening one.
class RepCounter {
public:
    explicit RepCounter(RepPhases phases) : p_(phases), closing_(phases.start > phases.turn) { reset(); }

    // Feed one (smoothed) angle. Returns true on the frame a rep completes.
    bool update(float angle) {
        extreme_ = closing_ ? std::min(extreme_, angle) : std::max(extreme_, angle);
        if (!turned_ && further(angle, p_.turn)) {
            turned_ = true;
        } else if (turned_ && further(p_.start, angle)) {
            turned_ = false;
            ++reps_;
            lastGood_ = !further(p_.goodDepth, extreme_);  // reached goodDepth (or beyond)
            reset();
            return true;
        }
        return false;
    }

    int reps() const { return reps_; }
    bool lastRepGood() const { return lastGood_; }

private:
    // Is a further along the movement than b?
    bool further(float a, float b) const { return closing_ ? a < b : a > b; }
    void reset() { extreme_ = p_.start; }

    RepPhases p_;
    bool closing_;
    bool turned_ = false;
    int reps_ = 0;
    bool lastGood_ = false;
    float extreme_;  // furthest angle reached in the current rep
};
