#include "scene/auto_exposure.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <utility>

#include "scene/day_light.hpp"

namespace stageforge {
namespace {

constexpr float kSameStops = 0.01F;
constexpr int kEnoughSame = 2;
constexpr float kUsedTo = 3;
constexpr float kCurveKey = 0.18F;

float curveStops(const std::vector<stagekit::ExposurePoint>& curve, float need) {
    if (curve.empty()) {
        return 0;
    }
    const auto after = std::ranges::upper_bound(curve, need, {}, &stagekit::ExposurePoint::need);
    if (after == curve.begin()) {
        return curve.front().stops;
    }
    if (after == curve.end()) {
        return curve.back().stops;
    }
    const stagekit::ExposurePoint& before = *std::prev(after);
    const float share = (need - before.need) / (after->need - before.need);
    return std::lerp(before.stops, after->stops, share);
}

}  // namespace

float measuredStops(std::vector<float> stops, const stagekit::Exposure& eye) {
    std::ranges::sort(stops);
    const auto count = static_cast<float>(stops.size());
    const auto last = static_cast<std::ptrdiff_t>(stops.size()) - 1;
    const auto first =
        std::min(static_cast<std::ptrdiff_t>(count * std::clamp(eye.darkCut, 0.0F, 1.0F)), last);
    const auto end =
        std::max(static_cast<std::ptrdiff_t>(count * (1 - std::clamp(eye.brightCut, 0.0F, 1.0F))),
                 first + 1);
    const float total = std::accumulate(stops.begin() + first, stops.begin() + end, 0.0F);
    return total / static_cast<float>(end - first);
}

float exposureFor(float measured, const stagekit::Exposure& eye) {
    const float need = std::log2(kCurveKey) - measured;
    const float stops = std::clamp(need + curveStops(eye.curve, need), eye.lowest, eye.highest);
    return kMiddleGray / kCurveKey * std::exp2(stops);
}

void AutoExposure::begin(float seconds) {
    passed_ = seconds - seconds_;
    seconds_ = seconds;
    if (isSettled()) {
        same_ = 0;
    }
}

void AutoExposure::see(std::vector<float> stops, const stagekit::Exposure& eye) {
    const float next = std::log2(exposureFor(measuredStops(std::move(stops), eye), eye));
    same_ = target_ && std::fabs(next - *target_) < kSameStops ? same_ + 1 : 0;
    target_ = next;
}

void AutoExposure::adapt(const stagekit::Exposure& eye) {
    if (!target_) {
        return;
    }
    if (!current_ || passed_ <= 0 || eye.seconds <= 0) {
        current_ = target_;
        return;
    }
    const float share = 1 - std::exp(-kUsedTo * passed_ / eye.seconds);
    current_ = std::lerp(*current_, *target_, share);
}

std::optional<float> AutoExposure::exposure() const {
    return current_ ? std::optional(std::exp2(*current_)) : std::nullopt;
}

bool AutoExposure::isSettled() const {
    return current_ && same_ >= kEnoughSame && std::fabs(*current_ - *target_) < kSameStops;
}

}  // namespace stageforge
