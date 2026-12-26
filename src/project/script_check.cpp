#include "project/script_check.hpp"

namespace stageforge {
namespace {

using namespace std::chrono_literals;

constexpr auto kTypingPause = 400ms;

}  // namespace

bool ScriptCheck::canCheck() const {
    return editor_.script() && editor_.script()->kind == CodeKind::Script;
}

stagekit::IScriptGuide& ScriptCheck::guide() {
    if (game_ != &files_.game()) {
        game_ = &files_.game();
        guide_ = game_->scriptGuide();
    }
    return *guide_;
}

void ScriptCheck::update() {
    if (seen_ != editor_.edits()) {
        seen_ = editor_.edits();
        edited_ = Clock::now();
        pending_ = true;
    }
    if (!pending_ || Clock::now() - edited_ < kTypingPause) {
        return;
    }
    pending_ = false;
    problems_.clear();
    if (canCheck()) {
        const std::string& text = editor_.script()->text;
        problems_ =
            guide().problems(text, stagekit::gatherModules({text}, files_.extensions().reader()));
    }
}

std::vector<stagekit::ScriptHint> ScriptCheck::hints(stagekit::ScriptSpot spot) {
    if (!canCheck()) {
        return {};
    }
    return guide().hints(editor_.script()->text, spot);
}

}  // namespace stageforge
