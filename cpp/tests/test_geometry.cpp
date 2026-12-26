#include <cmath>

#include <gtest/gtest.h>

#include "squat_counter.hpp"

TEST(AngleDeg, RightAngle) { EXPECT_NEAR(angleDeg({1, 0}, {0, 0}, {0, 1}), 90.f, 1e-3f); }

TEST(AngleDeg, StraightLineIs180) {
    // Near 180 degrees acos is very sensitive to float rounding (and the divide-by-zero guard),
    // so a straight limb reads a fraction of a degree short. Real keypoints are tens of pixels
    // apart; 0.1 degree is far below any rep threshold.
    EXPECT_NEAR(angleDeg({0, -100}, {0, 0}, {0, 100}), 180.f, 0.1f);
}

TEST(AngleDeg, SameDirectionIsZero) { EXPECT_NEAR(angleDeg({2, 0}, {0, 0}, {5, 0}), 0.f, 0.1f); }

TEST(AngleDeg, IndependentOfSegmentLength) {
    EXPECT_NEAR(angleDeg({1, 0}, {0, 0}, {1, 1}), angleDeg({100, 0}, {0, 0}, {3, 3}), 1e-3f);
}

TEST(AngleDeg, DegenerateJointStaysFinite) {
    // Two keypoints on top of each other (e.g. a bad detection) must not produce NaN.
    EXPECT_TRUE(std::isfinite(angleDeg({0, 0}, {0, 0}, {0, 1})));
}

TEST(LeanFromVertical, UprightIsZero) {
    // Image y grows downward, so the shoulder is above the hip at a smaller y.
    EXPECT_NEAR(leanFromVertical({0, 0}, {0, -10}), 0.f, 1e-3f);
}

TEST(LeanFromVertical, FortyFiveDegreesEitherSide) {
    EXPECT_NEAR(leanFromVertical({0, 0}, {10, -10}), 45.f, 1e-3f);
    EXPECT_NEAR(leanFromVertical({0, 0}, {-10, -10}), 45.f, 1e-3f);
}

TEST(Ema, FirstValuePassesThrough) {
    Ema ema(0.4f);
    EXPECT_FLOAT_EQ(ema(42.f), 42.f);
}

TEST(Ema, BlendsTowardNewValues) {
    Ema ema(0.5f);
    ema(0.f);
    EXPECT_FLOAT_EQ(ema(10.f), 5.f);
    EXPECT_FLOAT_EQ(ema(10.f), 7.5f);
}
