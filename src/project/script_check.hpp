#pragma once

#include <chrono>
#include <memory>
#include <vector>

#include "project/project_files.hpp"
#include "project/script_editor.hpp"
#include "stagekit/framework/script_guide.hpp"

namespace stageforge {

class ScriptCheck {
public:
    ScriptCheck(const ScriptEditor& editor, const ProjectFiles& files)
        : editor_(editor), files_(files) {}

    void update();
    [[nodiscard]] std::vector<stagekit::ScriptHint> hints(stagekit::ScriptSpot spot);
    [[nodiscard]] const std::vector<stagekit::ScriptProblem>& problems() const { return problems_; }

private:
    using Clock = std::chrono::steady_clock;

    [[nodiscard]] bool canCheck() const;
    [[nodiscard]] stagekit::IScriptGuide& guide();

    const ScriptEditor& editor_;
    const ProjectFiles& files_;
    const stagekit::IFramework* game_ = nullptr;
    std::unique_ptr<stagekit::IScriptGuide> guide_;
    std::vector<stagekit::ScriptProblem> problems_;
    Clock::time_point edited_;
    unsigned seen_ = 0;
    bool pending_ = false;
};

}  // namespace stageforge
