#include "editor/live_camera.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kPi = std::numbers::pi_v<float>;
constexpr float kHalfTurn = 32768;
constexpr float kBehind = 600;
constexpr float kAbove = 350;
constexpr float kPitch = -0.3F;
constexpr float kLookAhead = 1000;
constexpr float kLensDegrees = 67.38F;

void lookFrom(Camera& camera, const Vec3& eye, const Vec3& target) {
    const Vec3 ahead = stagekit::normalized(target - eye);
    camera.place(eye, std::atan2(-ahead.x, -ahead.z), std::asin(std::clamp(ahead.y, -1.0F, 1.0F)));
}

}  // namespace

void LiveCamera::setMode(CameraMode mode) {
    if (mode_ == CameraMode::Steer && mode != mode_) {
        link_.aimCamera(std::nullopt);
    }
    mode_ = mode;
    restart();
}

void LiveCamera::restart() {
    followed_.reset();
    room_.reset();
}

void LiveCamera::update() {
    const stagekit::LiveGame& game = link_.game();
    if (mode_ == CameraMode::Steer) {
        steer();
    }
    if (!follows()) {
        return;
    }
    if (const auto room = static_cast<unsigned>(std::max(0, game.room)); room_ != room) {
        room_ = room;
        navigator_.showRoom(room);
    }
    const stagekit::Matrix shift = navigator_.shift(*room_);
    if (mode_ == CameraMode::Follow) {
        follow(*game.player, shift);
    } else if (game.camera) {
        lookFrom(navigator_.camera(), shift.point(game.camera->eye),
                 shift.point(game.camera->target));
    }
}

void LiveCamera::steer() {
    const Camera& camera = navigator_.camera();
    if (const Vec3 target = camera.eye() + camera.forward() * kLookAhead; target != followed_) {
        followed_ = target;
        const stagekit::Matrix inside =
            navigator_.shift(static_cast<unsigned>(std::max(0, link_.game().room))).inverse();
        link_.aimCamera(
            stagekit::CameraPose{inside.point(camera.eye()), inside.point(target), kLensDegrees});
    }
}

void LiveCamera::follow(const stagekit::LivePlayer& player, const stagekit::Matrix& shift) {
    Camera& camera = navigator_.camera();
    if (followed_) {
        camera.shift(shift.direction(player.position - *followed_));
    } else {
        const float turn = static_cast<float>(player.angle) * kPi / kHalfTurn;
        const Vec3 back{-std::sin(turn) * kBehind, kAbove, -std::cos(turn) * kBehind};
        camera.place(player.position + back, turn + kPi, kPitch);
        camera.move(shift);
    }
    followed_ = player.position;
}

}  // namespace stageforge
