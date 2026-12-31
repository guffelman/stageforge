#include "editor/live_mod.hpp"

#include <utility>

#include "courage/mod/built_mod.hpp"
#include "editor/start_game.hpp"

namespace stageforge {
namespace {

using namespace std::chrono_literals;

constexpr auto kSettled = 300ms;

}  // namespace

void LiveMod::update() {
    const OtherMods& others = playtest_.otherMods();
    if (playing() && others.restartsGame() && others.changed() && live_.playerPoint() &&
        restartedAt_ != others.revision()) {
        restartedAt_ = others.revision();
        restartHere(editor_, playtest_, live_);
        return;
    }
    Document& document = editor_.document();
    if (playing() && live_.active()) {
        document.remakeStage();
    }
    Seen now{document.animations().revision(),
             document.models().revision(),
             document.sounds().revision(),
             document.talks().revision(),
             document.menu().revision(),
             document.items().revision(),
             document.missions().revision(),
             document.effects().revision(),
             document.cutscenes().part().revision(),
             document.itemShapes().revision(),
             document.files().revision(),
             document.plugins().part().revision(),
             document.stageRemakes(),
             document.scriptPlaces(),
             playtest_.flow().script()};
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
    const stagekit::BuiltMod draft(document.draft());
    const stagekit::ModChange change = playtest_.changeTo(draft);
    if (!change.any) {
        return;
    }
    playtest_.refresh(draft);
    if (document.isStageRemade()) {
        live_.noteLoaded();
    }
    if (change.files) {
        live_.reload();
    }
}

void LiveMod::save() {
    const stagekit::BuiltMod mod(editor_.document().save());
    if (!playing()) {
        return;
    }
    const bool reload = live_.needsReload() || (pending_ && playtest_.changeTo(mod).files);
    playtest_.refresh(mod);
    live_.noteLoaded();
    pending_ = false;
    if (reload && live_.active()) {
        live_.reload();
    }
}

}  // namespace stageforge
