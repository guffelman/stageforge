#pragma once

#include <filesystem>
#include <nlohmann/json_fwd.hpp>
#include <optional>
#include <string>

#include "editor/editor.hpp"
#include "editor/live_mod.hpp"
#include "play/playtest.hpp"
#include "project/modules.hpp"
#include "project/recent_projects.hpp"
#include "scene/level.hpp"
#include "ui/ui_feed.hpp"

namespace stageforge {

class Session {
public:
    enum class StartStep { Modules, Projects };

    Session(Editor& editor, Playtest& playtest, LiveMod& liveMod, UiFeed& feed,
            RecentProjects& recent, Modules& modules)
        : editor_(editor),
          playtest_(playtest),
          liveMod_(liveMod),
          feed_(feed),
          recent_(recent),
          modules_(modules) {}

    void useGame(const std::string& id);
    void createProject(const std::filesystem::path& path, const std::string& module);
    void openProject(const std::filesystem::path& path, const std::string& module = {});
    void copyProject(const std::filesystem::path& path);
    void editProject(const nlohmann::json& in);
    void leaveOut();
    void save();
    void exportMod(const std::filesystem::path& file);
    void quit(const nlohmann::json& in);

    [[nodiscard]] bool mayLeave(const nlohmann::json& in);
    [[nodiscard]] bool mayStopGame(const nlohmann::json& in);
    [[nodiscard]] bool asking() const { return asking_; }
    [[nodiscard]] nlohmann::json modules() const;
    [[nodiscard]] unsigned modulesRevision() const { return modules_.revision(); }
    [[nodiscard]] bool quitting() const { return quitting_; }

    void askForProject() { asking_ = true; }
    void requireModule();
    void allowPlugin(const std::string& plugin);
    void lookAgain();
    void tryAgain();
    void showStart(StartStep step) const;
    void closeStart();
    void showStage();
    void start();
    void tellProblems();

private:
    struct Asked {
        std::filesystem::path path;
        std::string name;
        std::string module;
    };

    void use(level::Project project, const std::string& module);
    void ask(const level::Project& project, std::string module);
    void noteRecent();
    [[nodiscard]] nlohmann::json recentProjects() const;

    Editor& editor_;
    Playtest& playtest_;
    LiveMod& liveMod_;
    UiFeed& feed_;
    RecentProjects& recent_;
    Modules& modules_;
    std::optional<Asked> asked_;
    std::string stage_;
    bool restoresTab_ = true;
    bool asking_ = false;
    bool quitting_ = false;
};

}  // namespace stageforge
