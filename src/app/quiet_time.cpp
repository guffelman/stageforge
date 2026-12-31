#include "app/quiet_time.hpp"

#include <algorithm>

namespace stageforge {
namespace {

constexpr Uint64 kPause = SDL_MS_TO_NS(3000);
constexpr Uint64 kMeasureGap = SDL_MS_TO_NS(5000);
constexpr double kBusyShare = 0.5;

}  // namespace

bool isQuiet(const QuietSigns& signs) {
    return signs.sinceInput >= kPause && !signs.isOnBattery && signs.othersShare < kBusyShare;
}

double othersShare(const CpuTimes& before, const CpuTimes& now) {
    const double all = now.all - before.all;
    const double others = now.busy - before.busy - (now.own - before.own);
    return all > 0 ? std::clamp(others / all, 0.0, 1.0) : 1;
}

void QuietTime::handle(const SDL_Event& event) {
    if (event.type >= SDL_EVENT_KEY_DOWN && event.type < SDL_EVENT_CLIPBOARD_UPDATE) {
        lastInput_ = SDL_GetTicksNS();
    }
}

bool QuietTime::update() {
    const Uint64 now = SDL_GetTicksNS();
    if (now >= nextMeasure_) {
        nextMeasure_ = now + kMeasureGap;
        measure();
    }
    signs_.sinceInput = now - lastInput_;
    return isQuiet(signs_);
}

void QuietTime::measure() {
    signs_.isOnBattery = SDL_GetPowerInfo(nullptr, nullptr) == SDL_POWERSTATE_ON_BATTERY;
    const std::optional<CpuTimes> times = cpuTimes();
    signs_.othersShare = times_ && times ? othersShare(*times_, *times) : 1;
    times_ = times;
}

}  // namespace stageforge
