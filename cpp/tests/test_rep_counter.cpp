#include <initializer_list>

#include <gtest/gtest.h>

#include "exercise.hpp"
#include "rep_counter.hpp"

namespace {

const RepPhases kSquat = exercises::squat().phases;                  // start 160, turn 110, goodDepth 95
const RepPhases kPress{.start = 90, .turn = 150, .goodDepth = 165};  // opening movement

// Feeds angles and returns how many reps completed during the sequence.
int feed(RepCounter& c, std::initializer_list<float> angles) {
    int completed = 0;
    for (float a : angles) completed += c.update(a);
    return completed;
}

}  // namespace

TEST(RepCounter, StartsAtZero) { EXPECT_EQ(RepCounter(kSquat).reps(), 0); }

TEST(RepCounter, DeepRepIsGood) {
    RepCounter c(kSquat);
    EXPECT_EQ(feed(c, {170, 140, 100, 90, 100, 140, 170}), 1);
    EXPECT_TRUE(c.lastRepGood());
}

TEST(RepCounter, ShallowRepCountsButIsNotGood) {
    RepCounter c(kSquat);
    EXPECT_EQ(feed(c, {170, 105, 170}), 1);  // past turn, never reaches goodDepth
    EXPECT_FALSE(c.lastRepGood());
}

TEST(RepCounter, ReachingGoodDepthExactlyIsGood) {
    RepCounter c(kSquat);
    feed(c, {170, 95, 170});
    EXPECT_TRUE(c.lastRepGood());
}

TEST(RepCounter, NoRepWithoutPassingTurn) {
    RepCounter c(kSquat);
    EXPECT_EQ(feed(c, {170, 120, 170, 125, 170}), 0);
}

TEST(RepCounter, RepCountsOnlyWhenBackPastStart) {
    RepCounter c(kSquat);
    EXPECT_EQ(feed(c, {170, 90, 150}), 0);  // still short of start
    EXPECT_EQ(feed(c, {165}), 1);
}

TEST(RepCounter, JitterAroundThresholdsDoesNotDoubleCount) {
    // Hysteresis: noise around turn or start must not create extra reps.
    RepCounter c(kSquat);
    EXPECT_EQ(feed(c, {170, 108, 112, 108, 112, 108, 170}), 1);
    EXPECT_EQ(feed(c, {158, 162, 158, 162}), 0);
    EXPECT_EQ(c.reps(), 1);
}

TEST(RepCounter, DepthIsJudgedPerRep) {
    RepCounter c(kSquat);
    feed(c, {170, 90, 170});
    EXPECT_TRUE(c.lastRepGood());
    feed(c, {105, 170});
    EXPECT_EQ(c.reps(), 2);
    EXPECT_FALSE(c.lastRepGood());  // the first rep's depth must not carry over
}

TEST(RepCounter, OpeningMovementCountsInTheOtherDirection) {
    RepCounter c(kPress);
    EXPECT_EQ(feed(c, {80, 120, 170, 120, 80}), 1);
    EXPECT_TRUE(c.lastRepGood());
}

TEST(RepCounter, OpeningMovementShortOfLockoutIsNotGood) {
    RepCounter c(kPress);
    EXPECT_EQ(feed(c, {80, 155, 80}), 1);
    EXPECT_FALSE(c.lastRepGood());
}

TEST(RepCounter, OpeningMovementIgnoresClosingMotion) {
    RepCounter c(kPress);
    EXPECT_EQ(feed(c, {80, 40, 80, 30, 80}), 0);  // moving the wrong way is never a rep
}
