#pragma once

#include <SDL3/SDL.h>

#include <optional>

#include "platform/cpu_times.hpp"

namespace stageforge {

struct QuietSigns {
    Uint64 sinceInput = 0;
    bool isOnBattery = false;
    double othersShare = 0;
};

[[nodiscard]] bool isQuiet(const QuietSigns& signs);
[[nodiscard]] double othersShare(const CpuTimes& before, const CpuTimes& now);

class QuietTime {
public:
    void handle(const SDL_Event& event);
    [[nodiscard]] bool update();

private:
    void measure();

    Uint64 lastInput_ = SDL_GetTicksNS();
    Uint64 nextMeasure_ = 0;
    std::optional<CpuTimes> times_;
    QuietSigns signs_{.othersShare = 1};
};

}  // namespace stageforge
