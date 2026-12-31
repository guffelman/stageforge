#pragma once

#include <cstddef>
#include <optional>
#include <set>
#include <string>

#include "editor/editor.hpp"
#include "editor/live_camera.hpp"
#include "editor/live_edits.hpp"
#include "play/moment_track.hpp"
#include "play/playtest.hpp"
#include "play/running_link.hpp"

namespace stageforge {

class LiveWorld {
public:
    LiveWorld(Editor& editor, Playtest& playtest)
        : editor_(editor), playtest_(playtest), link_(playtest.running()), edits_(link_) {}

    void update(bool isSeen);
    void setMode(CameraMode mode);
    void placePlayer();
    void freeze(bool on);
    void advance();

    [[nodiscard]] RunningLink::State state() const { return link_.state(); }
    [[nodiscard]] CameraMode mode() const { return mode_; }
    [[nodiscard]] bool active() const { return active_; }
    [[nodiscard]] bool following() const {
        return active_ && (mode_ == CameraMode::Follow || mode_ == CameraMode::Game);
    }
    [[nodiscard]] const std::optional<stagekit::Vec3>& player() const { return player_; }
    [[nodiscard]] bool isMoving() const { return active_ && track_.isMoving(); }
    [[nodiscard]] std::size_t leftOut() const { return leftOut_; }
    [[nodiscard]] bool frozen() const { return link_.heard() && link_.heard()->isFrozen; }
    [[nodiscard]] float pace() const { return link_.heard() ? link_.heard()->pace : 1; }
    [[nodiscard]] const std::string& strangeWeather() const { return strangeWeather_; }
    [[nodiscard]] unsigned stands() const { return stands_; }
    [[nodiscard]] const LiveEdits& edits() const { return edits_; }
    [[nodiscard]] bool can(stagekit::GameAbility what) const { return link_.can(what); }

private:
    [[nodiscard]] bool isHere() const;
    [[nodiscard]] bool steers() const { return mode_ == CameraMode::Steer; }
    void begin();
    void end();
    void sendChanges();
    void hearSky(const stagekit::GameView& view);
    void follow(const stagekit::GameView& view);
    void watchGame();
    void showThings();
    [[nodiscard]] LiveThing liveThing(const ShownThing& thing) const;
    void moveCamera(const stagekit::GameView& view);
    void steer();
    void restoreLens();
    [[nodiscard]] stagekit::CameraPose pose() const;

    Editor& editor_;
    Playtest& playtest_;
    RunningLink& link_;
    LiveEdits edits_;
    unsigned launches_ = 0;
    unsigned stands_ = 0;
    CameraMode mode_ = CameraMode::Follow;
    bool active_ = false;
    unsigned timesHeard_ = 0;
    unsigned skyTicket_ = 0;
    MomentTrack track_;
    MomentTrack::Clock::time_point counted_;
    std::size_t leftOut_ = 0;
    std::optional<float> hour_;
    std::optional<std::size_t> weather_;
    std::string strangeWeather_;
    std::set<std::string> toldWeathers_;
    std::optional<stagekit::Vec3> player_;
    std::optional<stagekit::Vec3> followed_;
    std::optional<stagekit::CameraPose> steered_;
    std::optional<float> lens_;
};

}  // namespace stageforge
