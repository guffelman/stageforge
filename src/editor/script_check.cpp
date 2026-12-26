#include "editor/script_check.hpp"

#include "scene/level.hpp"
#include "stagekit/level/scripts.hpp"

namespace stageforge {
namespace {

using namespace std::chrono_literals;

constexpr auto kTypingPause = 400ms;

}  // namespace

bool ScriptCheck::canCheck() const {
    return editor_.script() && editor_.script()->kind == CodeKind::Script;
}

stagekit::ScriptGuide& ScriptCheck::guide() { return guide_ ? *guide_ : guide_.emplace(); }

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
        problems_ = guide().problems(
            text, stagekit::gatherModules({text}, level::moduleReader(project_.root())));
    }
}

std::vector<stagekit::ScriptHint> ScriptCheck::hints(stagekit::ScriptSpot spot) {
    if (!canCheck()) {
        return {};
    }
    return guide().hints(editor_.script()->text, spot);
}

}  // namespace stageforge
