#pragma once

#include <chrono>
#include <filesystem>
#include <vector>

#include "stagekit/plugin/game.hpp"

namespace stageforge {

struct OtherMod {
    std::filesystem::path folder;
    bool on = true;
};

class OtherMods {
public:
    [[nodiscard]] const std::vector<OtherMod>& list() const { return mods_; }
    [[nodiscard]] std::vector<std::filesystem::path> inUse() const;
    [[nodiscard]] bool restartsGame() const { return restartsGame_; }
    [[nodiscard]] bool changed() const { return changed_ || optionsChanged_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

    void set(std::vector<OtherMod> mods, bool restartsGame);
    void add(const std::filesystem::path& folder);
    void remove(const std::filesystem::path& folder);
    void setOn(const std::filesystem::path& folder, bool on);
    void setRestartsGame(bool on);
    void noteLoaded(const stagekit::IGame& game);
    void noteOptions();
    void watch(const stagekit::IGame& game);

private:
    using Clock = std::chrono::steady_clock;
    using FileTimes =
        std::vector<std::pair<std::filesystem::path, std::filesystem::file_time_type>>;

    [[nodiscard]] FileTimes readTimes(const stagekit::IGame& game) const;

    std::vector<OtherMod> mods_;
    bool restartsGame_ = false;
    bool changed_ = false;
    bool optionsChanged_ = false;
    FileTimes loaded_;
    FileTimes seen_;
    Clock::time_point looked_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
