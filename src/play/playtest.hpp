#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "play/flow_watch.hpp"
#include "play/game_process.hpp"
#include "play/mod_files.hpp"
#include "play/other_mods.hpp"
#include "play/save_library.hpp"
#include "play/start_point.hpp"
#include "stagekit/framework/framework.hpp"
#include "stagekit/link/game_link.hpp"

namespace stageforge {

struct PlayPaths {
    std::filesystem::path disc;
    std::filesystem::path data;
    std::filesystem::path program;
    std::filesystem::path bundledSaves;
};

class Playtest {
public:
    Playtest(stagekit::Frameworks frameworks, PlayPaths paths);

    [[nodiscard]] const stagekit::Frameworks& frameworks() const { return frameworks_; }
    [[nodiscard]] const stagekit::IFramework& framework() const { return *framework_; }
    [[nodiscard]] std::filesystem::path program() const;
    [[nodiscard]] const GameProcess& game() const { return game_; }
    [[nodiscard]] SaveLibrary& saves() { return saves_; }
    [[nodiscard]] const SaveLibrary& saves() const { return saves_; }
    [[nodiscard]] const OtherMods& otherMods() const { return otherMods_; }
    [[nodiscard]] stagekit::GameLink& link() { return link_; }
    [[nodiscard]] FlowWatch& flow() { return flow_; }
    [[nodiscard]] unsigned revision() const { return revision_ + game_.revision(); }

    void setProject(const std::filesystem::path& folder);
    void addMod(const std::filesystem::path& folder);
    void removeMod(const std::filesystem::path& folder);
    void setModOn(const std::filesystem::path& folder, bool on);
    void setRestartOnChange(bool on);
    [[nodiscard]] stagekit::GameOptions modOptions(const std::filesystem::path& folder) const;
    void setModOption(const std::filesystem::path& folder, const std::string& id,
                      const stagekit::OptionValue& value);
    void resetModOptions(const std::filesystem::path& folder);
    void setFramework(const std::string& id);
    void setProgram(const std::filesystem::path& chosen);
    void start(stagekit::Mod mod, const std::string& stage, const StartPoint& from,
               const std::filesystem::path& program);
    void move(const std::string& stage, const StartPoint& to);
    void requireConnected(std::string_view what) const;
    void restart(stagekit::Mod mod, const StartPoint& from);
    void stop() { game_.stop(); }
    void update();
    void connect() { framework_->installLink(link_, program()); }
    void refresh(stagekit::Mod mod);
    [[nodiscard]] bool holdsOverrides(const stagekit::Mod& mod) const;
    [[nodiscard]] bool holds(const stagekit::Mod& mod);
    [[nodiscard]] const stagekit::GameOptions& options() const;
    [[nodiscard]] unsigned optionsRevision() const;
    void setOption(const std::string& id, const stagekit::OptionValue& value);
    void runCode(const std::string& code);
    [[nodiscard]] std::vector<stagekit::LogLine> takeLines();

private:
    [[nodiscard]] std::filesystem::path home() const { return project_ / framework_->id(); }
    [[nodiscard]] std::filesystem::path gameFiles() const {
        return paths_.data / "play" / framework_->id() / "game_data";
    }
    void launch(stagekit::Mod mod, stagekit::StartPlace place,
                const std::filesystem::path& program);
    void readSettings();
    void readGame();
    void readOptions();
    void read(const std::filesystem::path& file);
    void write() const;

    stagekit::Frameworks frameworks_;
    PlayPaths paths_;
    std::filesystem::path project_;
    FlowWatch flow_;
    ModFiles held_;
    std::vector<std::filesystem::path> packs_;
    const stagekit::IFramework* framework_;
    std::map<std::string, std::string> programs_;
    SaveLibrary saves_;
    OtherMods otherMods_;
    GameProcess game_;
    stagekit::GameLink link_;
    stagekit::GameOptions options_;
    unsigned optionReads_ = 0;
    bool wasConnected_ = false;
    bool wasStopped_ = true;
    bool restarting_ = false;
    std::vector<stagekit::LogLine> answers_;
    unsigned visits_ = 0;
    unsigned revision_ = 0;
};

}  // namespace stageforge
