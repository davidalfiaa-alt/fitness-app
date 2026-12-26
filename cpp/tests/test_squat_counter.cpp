#include <initializer_list>

#include <gtest/gtest.h>

#include "squat_counter.hpp"

namespace {

constexpr float kUpright = 5;  // torso lean, degrees

// Feeds a sequence of knee angles with an upright torso and returns the last feedback.
Feedback feed(SquatCounter& c, std::initializer_list<float> knees) {
    Feedback fb = c.current();
    for (float k : knees) fb = c.update(k, kUpright);
    return fb;
}

}  // namespace

TEST(SquatCounter, StartsAtZero) {
    SquatCounter c;
    EXPECT_EQ(c.current().reps, 0);
    EXPECT_EQ(c.current().repMsg, "Start squatting");
}

TEST(SquatCounter, DeepRepIsGood) {
    SquatCounter c;
    const Feedback fb = feed(c, {170, 140, 100, 90, 100, 140, 170});
    EXPECT_EQ(fb.reps, 1);
    EXPECT_EQ(fb.repMsg, "Good rep!");
}

TEST(SquatCounter, ShallowRepCountsButAsksForDepth) {
    SquatCounter c;
    const Feedback fb = feed(c, {170, 105, 170});  // below kDown, never reaches kDepthOk
    EXPECT_EQ(fb.reps, 1);
    EXPECT_EQ(fb.repMsg, "Go deeper");
}

TEST(SquatCounter, NoRepWithoutGoingDown) {
    SquatCounter c;
    EXPECT_EQ(feed(c, {170, 120, 170, 125, 170}).reps, 0);
}

TEST(SquatCounter, RepCountsOnlyWhenStandingBackUp) {
    SquatCounter c;
    EXPECT_EQ(feed(c, {170, 90, 150}).reps, 0);  // still below kUp
    EXPECT_EQ(feed(c, {165}).reps, 1);
}

TEST(SquatCounter, JitterAroundThresholdDoesNotDoubleCount) {
    // Hysteresis: noise around kDown while squatting must not create extra reps.
    SquatCounter c;
    EXPECT_EQ(feed(c, {170, 108, 112, 108, 112, 108, 170}).reps, 1);
    EXPECT_EQ(feed(c, {158, 162, 158, 162}).reps, 1);  // noise around kUp while standing
}

TEST(SquatCounter, DepthIsJudgedPerRep) {
    SquatCounter c;
    EXPECT_EQ(feed(c, {170, 90, 170}).repMsg, "Good rep!");
    const Feedback fb = feed(c, {105, 170});
    EXPECT_EQ(fb.reps, 2);
    EXPECT_EQ(fb.repMsg, "Go deeper");  // the first rep's depth must not carry over
}

TEST(SquatCounter, LeanWarningIsLive) {
    SquatCounter c;
    EXPECT_EQ(c.update(170, 50).live, "Chest up!");
    EXPECT_EQ(c.update(170, 10).live, "");
}
