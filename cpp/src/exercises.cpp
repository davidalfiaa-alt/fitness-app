#include "exercise.hpp"

namespace exercises {

Exercise squat() {
    return {
        .name = "Squat",
        .angleLabel = "knee",
        .repAngle = {LHip, LKnee, LAnkle},
        .phases = {.start = 160, .turn = 110, .goodDepth = 95},
        .rules = {{.measure = SegmentTilt{LHip, LShoulder}, .max = 45, .message = "Chest up!"}},
        .startMsg = "Start squatting",
        .shallowMsg = "Go deeper",
    };
}

}  // namespace exercises
