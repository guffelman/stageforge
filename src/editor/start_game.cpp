#include "editor/start_game.hpp"

#include "stagekit/utility/error.hpp"

namespace stageforge {

void startGame(Editor& editor, Playtest& playtest) {
    const stagekit::IFramework& framework = playtest.framework();
    const std::filesystem::path program = playtest.program();
    if (program.empty()) {
        stagekit::fail("choose the {} program first", framework.title());
    }
    const StartPoint start = editor.startPoint();
    Document& document = editor.document();
    playtest.start(document.save(framework), document.scene().stage(), start, program);
}

}  // namespace stageforge
