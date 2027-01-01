#pragma once

#include <chrono>
#include <map>
#include <optional>
#include <string>

#include "editor/editor.hpp"
#include "editor/live_actors.hpp"
#include "editor/live_camera.hpp"
#include "stagekit/link/game_link.hpp"

namespace stageforge {

class LiveStage {
public:
    LiveStage(Editor& editor, stagekit::GameLink& link)
        : editor_(editor), link_(link), actors_(editor, link), camera_(editor.navigator(), link) {}

    void update();
    void freeze(bool on);
    void placePlayer();
    [[nodiscard]] std::optional<StartPoint> playerPoint() const;
    [[nodiscard]] StartPoint startPoint() const;
    void keepPlace();
    void noteLoaded();
    void noteCreatures();
    void reload();

    [[nodiscard]] LiveCamera& camera() { return camera_; }
    [[nodiscard]] const LiveCamera& camera() const { return camera_; }
    [[nodiscard]] bool active() const { return active_; }
    [[nodiscard]] bool following() const { return link_.connected() && camera_.follows(); }
    [[nodiscard]] bool frozen() const { return link_.connected() && link_.game().frozen; }
    [[nodiscard]] bool canKeepPlace() const;
    [[nodiscard]] bool needsReload() const;

private:
    using Clock = std::chrono::steady_clock;

    [[nodiscard]] bool isHere() const;
    void begin();
    void end();
    void openGameStage();
    [[nodiscard]] bool matchesGame() const;
    void showLayer();
    void followPlayer();
    void hearPlayer(const stagekit::LivePlayer& player);
    void showPlayer();
    void followClock();
    void watchSelected();
    void sendPoints();

    Editor& editor_;
    stagekit::GameLink& link_;
    LiveActors actors_;
    LiveCamera camera_;
    std::map<ObjectId, Object> loaded_;
    std::string loadedStage_;
    std::string opening_;
    ObjectId player_ = 0;
    stagekit::LivePlayer sentPlayer_;
    Clock::time_point playerSent_;
    int layer_ = -1;
    std::uint32_t watched_ = 0;
    std::map<ObjectId, Object> points_;
    unsigned pointsSeen_ = 0;
    Clock::time_point pointsSent_;
    unsigned visits_ = 0;
    bool active_ = false;
    float hour_ = -1;
    Clock::time_point hourSent_;
};

}  // namespace stageforge
