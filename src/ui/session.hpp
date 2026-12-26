#pragma once

#include <filesystem>
#include <nlohmann/json_fwd.hpp>
#include <string>

#include "editor/editor.hpp"
#include "editor/live_mod.hpp"
#include "play/playtest.hpp"
#include "project/recent_projects.hpp"
#include "scene/level.hpp"
#include "ui/ui_feed.hpp"

namespace stageforge {

class Session {
public:
    Session(Editor& editor, Playtest& playtest, LiveMod& liveMod, UiFeed& feed,
            RecentProjects& recent)
        : editor_(editor), playtest_(playtest), liveMod_(liveMod), feed_(feed), recent_(recent) {}

    void useGame(const std::string& id);
    void createProject(const std::filesystem::path& path);
    void openProject(const std::filesystem::path& path);
    void copyProject(const std::filesystem::path& path);
    void editProject(const nlohmann::json& in);
    void leaveOut();
    void save();
    void exportMod(const std::filesystem::path& file);
    void quit(const nlohmann::json& in);

    [[nodiscard]] bool mayLeave(const nlohmann::json& in);
    [[nodiscard]] bool mayStopGame(const nlohmann::json& in);
    [[nodiscard]] bool quitting() const { return quitting_; }

    void askForProject() { asking_ = true; }
    void showRecent() const;
    void showStage();
    void start();
    void tellProblems();

private:
    void use(level::Project project);
    void noteRecent();

    Editor& editor_;
    Playtest& playtest_;
    LiveMod& liveMod_;
    UiFeed& feed_;
    RecentProjects& recent_;
    std::string stage_;
    bool restoresTab_ = true;
    bool asking_ = false;
    bool quitting_ = false;
};

}  // namespace stageforge
