#include <cmath>
#include <initializer_list>
#include <numbers>
#include <optional>

#include <gtest/gtest.h>

#include "rep_engine.hpp"

namespace {

constexpr float kNoSmoothing = 1.0f;  // EMA alpha 1: the engine sees raw angles

cv::Point2f fromAngle(cv::Point2f origin, float degFromUp, float length) {
    const float r = degFromUp * std::numbers::pi_v<float> / 180.f;
    return origin + cv::Point2f(length * std::sin(r), -length * std::cos(r));  // image y grows downward
}

// A side-view squat pose: knee angle `knee` (180 = straight leg), torso leaning `lean` degrees.
// Only `side` is visible with confidence `conf`; the other side is barely detected.
Pose squatPose(float knee, float lean = 5, Side side = Side::Left, float conf = 0.9f) {
    Pose p{};
    for (auto& kp : p.kps) kp = {{0, 0}, 0.1f};
    const cv::Point2f kneePt{300, 400};
    const cv::Point2f hipPt = fromAngle(kneePt, 0, 120);         // thigh straight up from the knee
    const cv::Point2f anklePt = fromAngle(kneePt, knee, 120);    // shin at `knee` degrees from the thigh
    const cv::Point2f shoulderPt = fromAngle(hipPt, lean, 150);  // torso
    p.kps[onSide(LKnee, side)] = {kneePt, conf};
    p.kps[onSide(LHip, side)] = {hipPt, conf};
    p.kps[onSide(LAnkle, side)] = {anklePt, conf};
    p.kps[onSide(LShoulder, side)] = {shoulderPt, conf};
    return p;
}

Feedback feedKnees(RepEngine& e, std::initializer_list<float> knees, Side side = Side::Left) {
    Feedback fb = e.current();
    for (float k : knees) fb = e.update(squatPose(k, 5, side));
    return fb;
}

}  // namespace

TEST(Measure, JointAngleMatchesPose) {
    const auto a = measure(squatPose(100), JointAngle{LHip, LKnee, LAnkle}, Side::Left, 0.5f);
    ASSERT_TRUE(a);
    EXPECT_NEAR(*a, 100.f, 0.1f);
}

TEST(Measure, SegmentTiltMatchesPose) {
    const auto t = measure(squatPose(170, 30), SegmentTilt{LHip, LShoulder}, Side::Left, 0.5f);
    ASSERT_TRUE(t);
    EXPECT_NEAR(*t, 30.f, 0.1f);
}

TEST(Measure, LowConfidenceKeypointGivesNothing) {
    EXPECT_FALSE(measure(squatPose(100, 5, Side::Left, 0.3f), JointAngle{LHip, LKnee, LAnkle}, Side::Left, 0.5f));
}

TEST(FacingSide, PicksTheMoreVisibleSide) {
    const JointAngle knee{LHip, LKnee, LAnkle};
    EXPECT_EQ(facingSide(squatPose(100, 5, Side::Left), knee), Side::Left);
    EXPECT_EQ(facingSide(squatPose(100, 5, Side::Right), knee), Side::Right);
}

TEST(RepEngine, StartsWithTheExerciseStartMessage) {
    RepEngine e(exercises::squat(), 0.5f, kNoSmoothing);
    EXPECT_EQ(e.current().reps, 0);
    EXPECT_EQ(e.current().repMsg, "Start squatting");
}

TEST(RepEngine, CountsGoodAndShallowSquats) {
    RepEngine e(exercises::squat(), 0.5f, kNoSmoothing);
    Feedback fb = feedKnees(e, {170, 130, 90, 130, 170});
    EXPECT_EQ(fb.reps, 1);
    EXPECT_EQ(fb.repMsg, "Good rep!");
    fb = feedKnees(e, {130, 105, 130, 170});
    EXPECT_EQ(fb.reps, 2);
    EXPECT_EQ(fb.repMsg, "Go deeper");
}

TEST(RepEngine, WorksWhenTheRightSideFacesTheCamera) {
    RepEngine e(exercises::squat(), 0.5f, kNoSmoothing);
    EXPECT_EQ(feedKnees(e, {170, 90, 170}, Side::Right).reps, 1);
}

TEST(RepEngine, ReportsTheLiveAngle) {
    RepEngine e(exercises::squat(), 0.5f, kNoSmoothing);
    const Feedback fb = e.update(squatPose(123));
    ASSERT_TRUE(fb.angle);
    EXPECT_NEAR(*fb.angle, 123.f, 0.1f);
}

TEST(RepEngine, NoPoseKeepsTheCountAndHasNoAngle) {
    RepEngine e(exercises::squat(), 0.5f, kNoSmoothing);
    feedKnees(e, {170, 90, 170});
    const Feedback fb = e.update(std::nullopt);
    EXPECT_EQ(fb.reps, 1);
    EXPECT_FALSE(fb.angle);
}

TEST(RepEngine, UnreliableFramesAreSkipped) {
    // A low-confidence frame at the bottom must not count as reaching the turn.
    RepEngine e(exercises::squat(), 0.5f, kNoSmoothing);
    e.update(squatPose(170));
    e.update(squatPose(90, 5, Side::Left, 0.2f));
    EXPECT_EQ(e.update(squatPose(170)).reps, 0);
}

TEST(RepEngine, LeaningTooFarWarnsLive) {
    RepEngine e(exercises::squat(), 0.5f, kNoSmoothing);
    EXPECT_EQ(e.update(squatPose(120, 50)).live, "Chest up!");
    EXPECT_EQ(e.update(squatPose(120, 10)).live, "");
}

TEST(RepEngine, SmoothingDelaysTheTurnUntilTheAngleSettles) {
    // With smoothing, one noisy frame can't flip the phase on its own.
    RepEngine e(exercises::squat(), 0.5f, 0.4f);
    feedKnees(e, {170, 170, 100, 170, 170, 170});  // single-frame dip
    EXPECT_EQ(e.current().reps, 0);
}
