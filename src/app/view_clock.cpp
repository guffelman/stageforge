#include "app/view_clock.hpp"

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <limits>
#include <utility>

namespace stageforge {
namespace {

constexpr Uint64 kNever = std::numeric_limits<Uint64>::max();
constexpr Uint64 kArrivalPause = SDL_MS_TO_NS(100);
constexpr Uint64 kStillPause = SDL_MS_TO_NS(100);
constexpr Uint64 kMotionPause = SDL_MS_TO_NS(33);
constexpr Uint64 kAwake = SDL_SECONDS_TO_NS(5);

}  // namespace

void ViewClock::setBusy(bool busy) { changed_ |= std::exchange(busy_, busy) || busy; }

bool ViewClock::moves(Uint64 now) const {
    return animated_ && touched_ && now - *touched_ < kAwake;
}

Uint64 ViewClock::dueAt(Uint64 now) const {
    if (changed_ || busy_) {
        return now;
    }
    if (moves(now)) {
        return drawn_ + kMotionPause;
    }
    if (arrived_) {
        return drawn_ + kArrivalPause;
    }
    if (still_ < stills_) {
        return still_ == 0 ? drawn_ + kStillPause : drawn_;
    }
    return kNever;
}

int ViewClock::rest(Uint64 now, int most) const {
    const Uint64 at = dueAt(now);
    if (at <= now) {
        return 0;
    }
    const Uint64 left = SDL_NS_TO_MS(at - now);
    return left < static_cast<Uint64>(most) ? static_cast<int>(left) + 1 : most;
}

Uint64 ViewClock::drawn(Uint64 now) {
    const bool isStill = !changed_ && !busy_ && !arrived_ && !moves(now);
    still_ = isStill ? std::min(still_ + 1, stills_) : 0;
    changed_ = false;
    arrived_ = false;
    return now - std::exchange(drawn_, now);
}

}  // namespace stageforge
