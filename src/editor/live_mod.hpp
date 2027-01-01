#pragma once

#include <chrono>
#include <filesystem>
#include <optional>
#include <vector>

#include "editor/editor.hpp"
#include "editor/live_stage.hpp"
#include "play/playtest.hpp"

namespace stageforge {

class LiveMod {
public:
    LiveMod(Editor& editor, Playtest& playtest, LiveStage& live)
        : editor_(editor), playtest_(playtest), live_(live) {}

    void update();
    void save();

private:
    using Clock = std::chrono::steady_clock;

    struct Seen {
        unsigned animations = 0;
        unsigned models = 0;
        unsigned sounds = 0;
        unsigned talks = 0;
        unsigned menu = 0;
        unsigned items = 0;
        unsigned missions = 0;
        unsigned effects = 0;
        unsigned cutscenes = 0;
        unsigned itemShapes = 0;
        unsigned files = 0;
        unsigned plugins = 0;
        unsigned stage = 0;
        std::vector<stagekit::ScriptPlace> scripts;
        std::filesystem::path watched;
        std::vector<stagekit::PlacedCreature> creatures;
        bool operator==(const Seen&) const = default;
    };

    void publish(const stagekit::IMod& mod);
    [[nodiscard]] bool playing() const {
        return playtest_.game().state() == GameProcess::State::Playing;
    }

    Editor& editor_;
    Playtest& playtest_;
    LiveStage& live_;
    Seen seen_;
    Clock::time_point due_;
    std::optional<unsigned> restartedAt_;
    bool pending_ = false;
};

}  // namespace stageforge
