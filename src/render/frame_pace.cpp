#include "render/frame_pace.hpp"

#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <cmath>
#include <nlohmann/json.hpp>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_text.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

unsigned displayRate(SDL_Window* window) {
    const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(window));
    return mode != nullptr ? static_cast<unsigned>(std::lround(mode->refresh_rate)) : 0;
}

}  // namespace

FramePace::FramePace(SDL_Window* window, std::filesystem::path file)
    : window_(window), file_(std::move(file)) {
    if (std::filesystem::exists(file_)) {
        const json in =
            stagekit::parseJson(stagekit::readText(file_), stagekit::DamagedJson::IsDiscarded);
        const auto kept = in.is_object() ? in.value("frameRate", kDisplayRate) : kDisplayRate;
        rate_ = std::ranges::find(kFrameRates, kept) != kFrameRates.end() ? kept : kDisplayRate;
    }
}

void FramePace::setRate(unsigned rate) {
    if (!reaches(rate)) {
        stagekit::fail("this display cannot show {} frames a second", rate);
    }
    rate_ = rate;
    stagekit::replaceText(file_, json{{"frameRate", rate_}}.dump(2) + "\n");
}

bool FramePace::reaches(unsigned rate) const { return rate <= displayRate(window_); }

void FramePace::wait() {
    const bool followsDisplay = rate_ == kDisplayRate || rate_ >= displayRate(window_);
    const Uint64 now = SDL_GetTicksNS();
    next_ += followsDisplay ? 0 : SDL_NS_PER_SECOND / rate_;
    if (next_ <= now) {
        next_ = now;
    } else {
        SDL_DelayPrecise(next_ - now);
    }
}

}  // namespace stageforge
