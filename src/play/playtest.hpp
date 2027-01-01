#pragma once

#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <nlohmann/json_fwd.hpp>
#include <optional>
#include <string>
#include <vector>

#include "play/flow_watch.hpp"
#include "play/game_process.hpp"
#include "play/other_mods.hpp"
#include "play/running_link.hpp"
#include "play/save_library.hpp"
#include "play/start_point.hpp"
#include "play/test_photos.hpp"
#include "stagekit/link/game_link.hpp"
#include "stagekit/plugin/game.hpp"

namespace stageforge {

struct PlayPaths {
    std::filesystem::path disc;
    std::filesystem::path data;
    std::filesystem::path program;
    std::filesystem::path bundledSaves;
    std::filesystem::path testPhotos;
};

class Playtest {
public:
    Playtest(stagekit::Games games, PlayPaths paths, std::function<void()> wake = {});

    [[nodiscard]] const stagekit::Games& games() const { return games_; }
    [[nodiscard]] const stagekit::IGame& chosenGame() const { return *chosen_; }
    [[nodiscard]] std::filesystem::path program() const;
    [[nodiscard]] const GameProcess& game() const { return game_; }
    [[nodiscard]] SaveLibrary& saves() { return saves_; }
    [[nodiscard]] const SaveLibrary& saves() const { return saves_; }
    [[nodiscard]] TestPhotos& photos() { return photos_; }
    [[nodiscard]] const OtherMods& otherMods() const { return otherMods_; }
    [[nodiscard]] stagekit::GameLink& link() { return link_; }
    [[nodiscard]] RunningLink& running() { return running_; }
    [[nodiscard]] FlowWatch& flow() { return flow_; }
    [[nodiscard]] unsigned revision() const { return revision_ + game_.revision(); }
    [[nodiscard]] unsigned launches() const { return launches_; }

    void setProject(const std::filesystem::path& folder);
    void addMod(const std::filesystem::path& folder);
    void removeMod(const std::filesystem::path& folder);
    void setModOn(const std::filesystem::path& folder, bool on);
    void setRestartOnChange(bool on);
    [[nodiscard]] stagekit::GameOptions modOptions(const std::filesystem::path& folder) const;
    void setModOption(const std::filesystem::path& folder, const std::string& id,
                      const stagekit::OptionValue& value);
    void resetModOptions(const std::filesystem::path& folder);
    [[nodiscard]] const stagekit::IGame& game(const std::string& id) const;
    [[nodiscard]] bool hasGame(const std::string& id) const;
    void chooseGame(const std::string& id);
    [[nodiscard]] std::string missingGame() const;
    [[nodiscard]] const std::string& gameProblem() const { return gameProblem_; }
    void setProgram(const std::filesystem::path& chosen);
    [[nodiscard]] const std::filesystem::path& disc() const {
        return paths_.disc.empty() ? disc_ : paths_.disc;
    }
    void setDisc(const std::filesystem::path& chosen);
    [[nodiscard]] bool usesDisc() const { return chosen_->worlds() == nullptr; }
    [[nodiscard]] bool needsDisc() const;
    void start(const stagekit::IMod& mod, const std::string& stage, const StartPoint& from,
               const std::filesystem::path& program, const std::filesystem::path& changedMaps);
    void move(const std::string& stage, const StartPoint& to);
    void requireConnected(std::string_view what) const;
    void restart(const stagekit::IMod& mod, const StartPoint& from,
                 const std::filesystem::path& changedMaps);
    void stop() { game_.stop(); }
    void update();
    void connect();
    void refresh(const stagekit::IMod& mod);
    [[nodiscard]] stagekit::ModChange changeTo(const stagekit::IMod& mod);
    [[nodiscard]] const stagekit::GameOptions& options() const;
    [[nodiscard]] unsigned optionsRevision() const;
    void setOption(const std::string& id, const stagekit::OptionValue& value);
    void runCode(const std::string& code);
    void note(const std::string& text);
    [[nodiscard]] std::vector<stagekit::LogLine> takeLines();

private:
    [[nodiscard]] std::filesystem::path home() const { return project_ / chosen_->id(); }
    [[nodiscard]] std::filesystem::path gameFiles() const {
        return paths_.data / "play" / chosen_->id() / "game_data";
    }
    [[nodiscard]] std::shared_ptr<const stagekit::IMod> watched(const stagekit::IMod& mod);
    void updateRunning();
    void launch(const stagekit::IMod& mod, stagekit::StartPlace place,
                const std::filesystem::path& program);
    void readChoices();
    void writeChoice(const std::function<void(nlohmann::json& choices)>& change) const;
    void readSettings();
    void readGame();
    void readOptions();
    void read(const std::filesystem::path& file);
    void write() const;

    stagekit::Games games_;
    PlayPaths paths_;
    std::filesystem::path project_;
    std::filesystem::path changedMaps_;
    FlowWatch flow_;
    std::shared_ptr<const stagekit::IMod> held_;
    const stagekit::IGame* chosen_;
    std::string wanted_;
    std::string gameProblem_;
    std::map<std::string, std::string> programs_;
    std::filesystem::path disc_;
    SaveLibrary saves_;
    OtherMods otherMods_;
    GameProcess game_;
    stagekit::GameLink link_;
    RunningLink running_;
    TestPhotos photos_;
    stagekit::GameOptions options_;
    unsigned optionReads_ = 0;
    bool wasConnected_ = false;
    bool wasStopped_ = true;
    bool wasPlaying_ = false;
    bool restarting_ = false;
    std::vector<stagekit::LogLine> answers_;
    unsigned visits_ = 0;
    unsigned launches_ = 0;
    unsigned revision_ = 0;
};

}  // namespace stageforge
