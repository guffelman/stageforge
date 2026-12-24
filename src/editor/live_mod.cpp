#include "editor/live_mod.hpp"

#include <utility>

namespace stageforge {
namespace {

using namespace std::chrono_literals;

constexpr auto kSettled = 300ms;

}  // namespace

void LiveMod::update() {
    Document& document = editor_.document();
    Seen now{document.animations().revision(), document.models().revision(),
             document.sounds().revision(), document.files().revision(), document.scriptPlaces()};
    if (now != seen_) {
        seen_ = std::move(now);
        changed_ = Clock::now();
        pending_ = true;
    }
    if (!pending_ || !playing() || !live_.active() || !document.filesReady() ||
        Clock::now() - changed_ < kSettled) {
        return;
    }
    pending_ = false;
    const stagekit::Mod draft = document.draft();
    if (playtest_.holds(draft)) {
        return;
    }
    const bool reload = !playtest_.holdsOverrides(draft);
    playtest_.refresh(draft);
    if (reload) {
        live_.reload();
    }
}

void LiveMod::save() {
    const stagekit::Mod mod = editor_.document().save(playtest_.framework());
    if (!playing()) {
        return;
    }
    const bool reload = live_.needsReload() || (pending_ && !playtest_.holdsOverrides(mod));
    playtest_.refresh(mod);
    live_.noteLoaded();
    pending_ = false;
    if (reload && live_.active()) {
        live_.reload();
    }
}

}  // namespace stageforge
