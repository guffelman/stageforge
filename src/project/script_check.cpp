#include "project/script_check.hpp"

namespace stageforge {
namespace {

using namespace std::chrono_literals;

constexpr auto kTypingPause = 400ms;

}  // namespace

bool ScriptCheck::canCheck() const {
    return editor_.script() && editor_.script()->kind == CodeKind::Script;
}

stagekit::IScriptGuide* ScriptCheck::guide() {
    if (game_ != &files_.game()) {
        game_ = &files_.game();
        const stagekit::IScripting* scripting = game_->scripting();
        guide_ = scripting != nullptr ? scripting->scriptGuide() : nullptr;
    }
    return guide_.get();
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
    if (stagekit::IScriptGuide* const known = guide(); known != nullptr && canCheck()) {
        const std::string& text = editor_.script()->text;
        problems_ =
            known->problems(text, stagekit::gatherModules({text}, files_.extensions().reader()));
    }
}

std::vector<stagekit::ScriptHint> ScriptCheck::hints(stagekit::ScriptSpot spot) {
    stagekit::IScriptGuide* const known = guide();
    if (known == nullptr || !canCheck()) {
        return {};
    }
    return known->hints(editor_.script()->text, spot);
}

}  // namespace stageforge
