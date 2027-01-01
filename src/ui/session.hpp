#pragma once

#include <filesystem>
#include <nlohmann/json_fwd.hpp>
#include <optional>
#include <string>

#include "editor/editor.hpp"
#include "editor/live_mod.hpp"
#include "editor/recovery.hpp"
#include "play/playtest.hpp"
#include "project/modules.hpp"
#include "project/project_lock.hpp"
#include "project/recent_projects.hpp"
#include "scene/level.hpp"
#include "ui/ui_feed.hpp"

namespace stageforge {

class Session {
public:
    enum class StartStep { Modules, Projects };

    Session(Editor& editor, Playtest& playtest, LiveMod& liveMod, UiFeed& feed,
            RecentProjects& recent, Modules& modules, ProjectLock& lock, Recovery& recovery)
        : editor_(editor),
          playtest_(playtest),
          liveMod_(liveMod),
          feed_(feed),
          recent_(recent),
          modules_(modules),
          lock_(lock),
          recovery_(recovery) {}

    void useGame(const std::string& id);
    void createProject(const std::filesystem::path& path, const std::string& module);
    void openProject(const std::filesystem::path& path, const std::string& module = {});
    void copyProject(const std::filesystem::path& path);
    void editProject(const nlohmann::json& in);
    void leaveOut();
    void save();
    void exportMod(const std::filesystem::path& file);
    void requireBuilt();
    void quit(const nlohmann::json& in);
    void takeBack();
    void dropUnsaved() { recovery_.drop(); }

    [[nodiscard]] bool mayLeave(const nlohmann::json& in);
    [[nodiscard]] bool mayExport(const nlohmann::json& in);
    [[nodiscard]] bool mayStopGame(const nlohmann::json& in);
    [[nodiscard]] bool asking() const { return asking_; }
    [[nodiscard]] nlohmann::json modules() const;
    void useDisc(const std::filesystem::path& disc);
    void noteDisc(const std::string& problem) { discProblem_ = problem; }
    [[nodiscard]] nlohmann::json disc() const;
    [[nodiscard]] bool needsDisc() const;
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
    [[nodiscard]] bool isSettled(const nlohmann::json& in);
    [[nodiscard]] bool openLast();
    void finishDisc(const std::filesystem::path& disc, unsigned openings);
    [[nodiscard]] nlohmann::json recentProjects() const;

    Editor& editor_;
    Playtest& playtest_;
    LiveMod& liveMod_;
    UiFeed& feed_;
    RecentProjects& recent_;
    Modules& modules_;
    ProjectLock& lock_;
    Recovery& recovery_;
    std::optional<Asked> asked_;
    std::string stage_;
    std::string discProblem_;
    bool readsDisc_ = false;
    bool restoresTab_ = true;
    bool asking_ = false;
    bool quitting_ = false;
};

}  // namespace stageforge
