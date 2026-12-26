#include "rep_engine.hpp"

#include <utility>

namespace {

template <class... Fs>
struct Overloaded : Fs... {
    using Fs::operator()...;
};

}  // namespace

std::optional<float> measure(const Pose& pose, const Measure& m, Side side, float minConf) {
    auto kp = [&](Kp leftName) -> const Keypoint& { return pose.kps[onSide(leftName, side)]; };
    auto reliable = [&](auto... names) { return ((kp(names).conf >= minConf) && ...); };

    return std::visit(Overloaded{
                          [&](const JointAngle& j) -> std::optional<float> {
                              if (!reliable(j.a, j.b, j.c)) return std::nullopt;
                              return angleDeg(kp(j.a).pt, kp(j.b).pt, kp(j.c).pt);
                          },
                          [&](const SegmentTilt& s) -> std::optional<float> {
                              if (!reliable(s.from, s.to)) return std::nullopt;
                              return leanFromVertical(kp(s.from).pt, kp(s.to).pt);
                          },
                      },
                      m);
}

Side facingSide(const Pose& pose, const JointAngle& angle) {
    auto conf = [&](Side s) {
        return pose.kps[onSide(angle.a, s)].conf + pose.kps[onSide(angle.b, s)].conf +
               pose.kps[onSide(angle.c, s)].conf;
    };
    return conf(Side::Left) >= conf(Side::Right) ? Side::Left : Side::Right;
}

RepEngine::RepEngine(Exercise exercise, float minConf, float smoothing)
    : ex_(std::move(exercise)),
      minConf_(minConf),
      counter_(ex_.phases),
      repEma_(smoothing),
      ruleEma_(ex_.rules.size(), Ema(smoothing)) {
    fb_.repMsg = ex_.startMsg;
}

Feedback RepEngine::update(const std::optional<Pose>& pose) {
    fb_.angle.reset();
    if (!pose) return fb_;

    const Side side = facingSide(*pose, ex_.repAngle);
    const auto raw = measure(*pose, ex_.repAngle, side, minConf_);
    if (!raw) return fb_;  // unreliable frame: keep the last state rather than guess

    const float angle = repEma_(*raw);
    fb_.angle = angle;
    if (counter_.update(angle)) {
        fb_.reps = counter_.reps();
        fb_.repMsg = counter_.lastRepGood() ? "Good rep!" : ex_.shallowMsg;
    }

    fb_.live.clear();
    for (std::size_t i = 0; i < ex_.rules.size(); ++i) {
        const FormRule& rule = ex_.rules[i];
        const auto v = measure(*pose, rule.measure, side, minConf_);
        if (!v) continue;
        const float smoothed = ruleEma_[i](*v);
        if (fb_.live.empty() && (smoothed < rule.min || smoothed > rule.max)) fb_.live = rule.message;
    }
    return fb_;
}
