#include "editor/start_game.hpp"

#include "stagekit/utility/error.hpp"

namespace stageforge {

void startGame(Editor& editor, Playtest& playtest, LiveStage& live) {
    const stagekit::IFramework& framework = playtest.framework();
    const std::filesystem::path program = playtest.program();
    if (program.empty()) {
        stagekit::fail("choose the {} program first", framework.title());
    }
    const StartPoint start = live.startPoint();
    Document& document = editor.document();
    playtest.start(document.save(framework), document.scene().stage(), start, program);
    live.noteLoaded();
}

void moveGame(Editor& editor, Playtest& playtest, LiveStage& live) {
    const StartPoint start = live.startPoint();
    playtest.refresh(editor.document().save(playtest.framework()));
    playtest.move(editor.scene().stage(), start);
    live.noteLoaded();
}

}  // namespace stageforge
