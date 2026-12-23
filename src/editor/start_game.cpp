#include "editor/start_game.hpp"

#include "stagekit/utility/error.hpp"

namespace stageforge {

void startGame(Editor& editor, Playtest& playtest) {
    const IFramework& framework = playtest.framework();
    const std::filesystem::path program = playtest.program();
    if (program.empty()) {
        stagekit::fail("choose the {} program first", framework.title());
    }
    const StartPoint start = editor.navigator().startPoint();
    playtest.start(editor.document().save(framework), start, program);
}

}  // namespace stageforge
