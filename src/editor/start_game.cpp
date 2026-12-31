#include "editor/start_game.hpp"

#include <utility>

#include "courage/mod/built_mod.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

struct SavedProject {
    stagekit::Mod mod;
    std::filesystem::path changedMaps;
};

SavedProject saveForGame(Document& document) {
    SavedProject out{.mod = document.save(), .changedMaps = {}};
    document.finishWrites();
    if (document.place() != nullptr) {
        out.changedMaps = document.mapFolder();
    }
    return out;
}

}  // namespace

void startGame(Editor& editor, Playtest& playtest, LiveStage& live, const StartPoint& start) {
    const std::filesystem::path program = playtest.program();
    if (program.empty()) {
        stagekit::fail("choose the {} program first", playtest.chosenGame().title());
    }
    Document& document = editor.document();
    const auto [mod, changedMaps] = saveForGame(document);
    playtest.start(stagekit::BuiltMod(mod), document.scene().stage(), start, program, changedMaps);
    live.noteLoaded();
}

void moveGame(Editor& editor, Playtest& playtest, LiveStage& live, const StartPoint& start) {
    playtest.refresh(stagekit::BuiltMod(saveForGame(editor.document()).mod));
    playtest.move(editor.scene().stage(), start);
    live.noteLoaded();
}

void testObject(Editor& editor, Playtest& playtest, LiveStage& live, const Object& object,
                std::vector<stagekit::StageBit> bits) {
    StartPoint start = editor.inFrontOf(object);
    start.bits = std::move(bits);
    if (live.active()) {
        moveGame(editor, playtest, live, start);
    } else if (playtest.game().running()) {
        stagekit::fail("the game is somewhere else, press Play here first");
    } else {
        startGame(editor, playtest, live, start);
    }
}

void restartHere(Editor& editor, Playtest& playtest, LiveStage& live) {
    const auto player = live.playerPoint();
    if (playtest.game().state() != GameProcess::State::Playing || !player) {
        stagekit::fail("press Play first, then the game can restart where Link stands");
    }
    const auto [mod, changedMaps] = saveForGame(editor.document());
    playtest.restart(stagekit::BuiltMod(mod), *player, changedMaps);
    live.noteLoaded();
}

}  // namespace stageforge
