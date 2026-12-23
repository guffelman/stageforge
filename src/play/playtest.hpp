#pragma once

#include <filesystem>
#include <map>
#include <string>

#include "play/framework.hpp"
#include "play/game_process.hpp"

namespace stageforge {

struct PlayPaths {
    std::filesystem::path disc;
    std::filesystem::path data;
    std::filesystem::path program;
};

class Playtest {
public:
    Playtest(Frameworks frameworks, PlayPaths paths);

    [[nodiscard]] const Frameworks& frameworks() const { return frameworks_; }
    [[nodiscard]] const IFramework& framework() const { return *framework_; }
    [[nodiscard]] std::filesystem::path program() const;
    [[nodiscard]] const GameProcess& game() const { return game_; }
    [[nodiscard]] unsigned revision() const { return revision_ + game_.revision(); }

    void setFramework(const std::string& id);
    void setProgram(const std::filesystem::path& chosen);
    void start(Mod mod, std::vector<std::filesystem::path> otherMods, const StartPoint& from,
               const std::filesystem::path& program);
    void stop() { game_.stop(); }
    void update() { game_.update(); }

private:
    [[nodiscard]] std::filesystem::path settingsFile() const { return paths_.data / "play.json"; }
    void read();
    void write() const;

    Frameworks frameworks_;
    PlayPaths paths_;
    const IFramework* framework_;
    std::map<std::string, std::string> programs_;
    GameProcess game_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
