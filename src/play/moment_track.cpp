#include "play/moment_track.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "utility/turn.hpp"

namespace stageforge {
namespace {

using stagekit::GameThing;
using stagekit::GameView;
using stagekit::Vec3;
using Turn = std::array<float, 4>;

constexpr double kLongestStep = 1;
constexpr double kLostLag = 0.25;
constexpr double kLearnShare = 0.1;
constexpr double kBehindPaces = 1.5;
constexpr double kMostBehind = 0.25;
constexpr std::size_t kMostHeld = 16;
constexpr float kJump = 5;
constexpr float kSpeedRoom = 2;
constexpr float kFastestCamera = 100;

double secondsOf(MomentTrack::Clock::time_point time) {
    return std::chrono::duration<double>(time.time_since_epoch()).count();
}

struct Step {
    float share = 0;
    float seconds = 0;

    [[nodiscard]] Vec3 between(const Vec3& from, const Vec3& to) const {
        return from + (to - from) * share;
    }
    [[nodiscard]] bool isJump(const Vec3& from, const Vec3& to, float speed) const {
        return stagekit::length(to - from) > kJump + kSpeedRoom * speed * seconds;
    }
};

Turn turnBetween(const Turn& from, const Turn& to, float share) {
    float along = 0;
    for (std::size_t part = 0; part < from.size(); ++part) {
        along += from[part] * to[part];
    }
    const float side = along < 0 ? -1.0F : 1.0F;
    Turn out{};
    for (std::size_t part = 0; part < out.size(); ++part) {
        out[part] = std::lerp(from[part], to[part] * side, share);
    }
    return normalized(out);
}

ShownThing thingBetween(const GameThing& from, const GameThing& to, const Step& step) {
    const float speed = std::fmax(stagekit::length(from.speed), stagekit::length(to.speed));
    if (step.isJump(from.position, to.position, speed)) {
        return {&from, from.position, from.turn};
    }
    return {&from, step.between(from.position, to.position),
            turnBetween(from.turn, to.turn, step.share)};
}

GameView viewBetween(const GameView& from, const GameView& to, const Step& step) {
    GameView out = from;
    if (!step.isJump(from.player, to.player, kFastestCamera)) {
        out.player = step.between(from.player, to.player);
    }
    if (!step.isJump(from.camera.eye, to.camera.eye, kFastestCamera)) {
        out.camera = {step.between(from.camera.eye, to.camera.eye),
                      step.between(from.camera.target, to.camera.target),
                      std::lerp(from.camera.fovY, to.camera.fovY, step.share)};
    }
    return out;
}

}  // namespace

void MomentTrack::clear() { *this = {}; }

void MomentTrack::receive(Moment moment, Clock::time_point now) {
    const double lag = secondsOf(now) - moment->seconds;
    if (!moments_.empty()) {
        const double step = moment->seconds - moments_.back()->seconds;
        if (step == 0) {
            moments_.back() = std::move(moment);
            return;
        }
        if (step < 0 || step > kLongestStep) {
            clear();
        } else {
            pace_ = pace_ == 0 ? step : std::lerp(pace_, step, kLearnShare);
        }
    }
    const bool isLost = moments_.empty() || std::fabs(lag - lag_) > kLostLag;
    lag_ = isLost ? lag : std::lerp(lag_, lag, kLearnShare);
    moments_.push_back(std::move(moment));
    if (moments_.size() > kMostHeld) {
        moments_.pop_front();
    }
}

void MomentTrack::update(Clock::time_point now) {
    if (moments_.empty()) {
        return;
    }
    const double wanted = secondsOf(now) - lag_ - std::min(kBehindPaces * pace_, kMostBehind);
    playhead_ = std::clamp(wanted, std::max(playhead_, moments_.front()->seconds),
                           moments_.back()->seconds);
    while (moments_.size() > 1 && moments_[1]->seconds <= playhead_) {
        moments_.pop_front();
    }
    place();
}

void MomentTrack::place() {
    shown_ = moments_.front();
    view_ = shown_->view;
    things_.clear();
    if (moments_.size() == 1) {
        for (const GameThing& thing : shown_->things) {
            things_.push_back({&thing, thing.position, thing.turn});
        }
        return;
    }
    if (std::exchange(next_, moments_[1]) != moments_[1]) {
        nextThings_.clear();
        for (const GameThing& thing : next_->things) {
            nextThings_.emplace(thing.id, &thing);
        }
    }
    const double seconds = next_->seconds - shown_->seconds;
    const Step step{.share = static_cast<float>((playhead_ - shown_->seconds) / seconds),
                    .seconds = static_cast<float>(seconds)};
    view_ = viewBetween(shown_->view, next_->view, step);
    for (const GameThing& thing : shown_->things) {
        const auto after = nextThings_.find(thing.id);
        things_.push_back(after != nextThings_.end()
                              ? thingBetween(thing, *after->second, step)
                              : ShownThing{&thing, thing.position, thing.turn});
    }
}

}  // namespace stageforge
