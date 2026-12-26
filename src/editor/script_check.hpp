#pragma once

#include <chrono>
#include <optional>
#include <vector>

#include "editor/script_editor.hpp"
#include "scene/level.hpp"
#include "stagekit/framework/script_guide.hpp"
#include "stagekit/level/project.hpp"

namespace stageforge {

class ScriptCheck {
public:
    ScriptCheck(const ScriptEditor& editor, const level::Project& project)
        : editor_(editor), project_(project) {}

    void update();
    [[nodiscard]] std::vector<stagekit::ScriptHint> hints(stagekit::ScriptSpot spot);
    [[nodiscard]] const std::vector<stagekit::ScriptProblem>& problems() const { return problems_; }

private:
    using Clock = std::chrono::steady_clock;

    [[nodiscard]] bool canCheck() const;
    [[nodiscard]] stagekit::ScriptGuide& guide();

    const ScriptEditor& editor_;
    const level::Project& project_;
    std::optional<stagekit::ScriptGuide> guide_;
    std::vector<stagekit::ScriptProblem> problems_;
    Clock::time_point edited_;
    unsigned seen_ = 0;
    bool pending_ = false;
};

}  // namespace stageforge
