#pragma once

#include <SDL3/SDL_video.h>

#include <array>
#include <filesystem>

namespace stageforge {

inline constexpr unsigned kDisplayRate = 0;
inline constexpr std::array<unsigned, 5> kFrameRates{kDisplayRate, 30, 60, 120, 240};

class FramePace {
public:
    FramePace(SDL_Window* window, std::filesystem::path file);

    void setRate(unsigned rate);
    [[nodiscard]] unsigned rate() const { return rate_; }
    [[nodiscard]] bool reaches(unsigned rate) const;
    void wait();

private:
    SDL_Window* window_;
    std::filesystem::path file_;
    unsigned rate_ = kDisplayRate;
    Uint64 next_ = 0;
};

}  // namespace stageforge
