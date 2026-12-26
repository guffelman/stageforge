#pragma once

#include <array>
#include <optional>
#include <string_view>

#include "editor/navigator.hpp"
#include "stagekit/link/game_link.hpp"
#include "stagekit/utility/names.hpp"

namespace stageforge {

enum class CameraMode { Free, Follow, Game, Steer };
inline constexpr std::array<std::string_view, 4> kCameraModeNames{"free", "follow", "game",
                                                                  "steer"};
[[nodiscard]] inline CameraMode readCameraMode(std::string_view name) {
    return stagekit::fromName<CameraMode>(kCameraModeNames, "camera", name);
}
[[nodiscard]] constexpr std::string_view nameOf(CameraMode value) {
    return kCameraModeNames[static_cast<std::size_t>(value)];
}

class LiveCamera {
public:
    LiveCamera(Navigator& navigator, stagekit::GameLink& link)
        : navigator_(navigator), link_(link) {}

    void setMode(CameraMode mode);
    void restart();
    void update();

    [[nodiscard]] CameraMode mode() const { return mode_; }
    [[nodiscard]] bool follows() const {
        return mode_ == CameraMode::Follow || mode_ == CameraMode::Game;
    }

private:
    void follow(const stagekit::LivePlayer& player, const stagekit::Matrix& shift);
    void steer();

    Navigator& navigator_;
    stagekit::GameLink& link_;
    CameraMode mode_ = CameraMode::Follow;
    std::optional<stagekit::Vec3> followed_;
    std::optional<unsigned> room_;
};

}  // namespace stageforge
