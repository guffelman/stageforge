#include "scene/camera.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kLookSpeed = 0.0035F;
constexpr float kMaxPitch = 1.55F;
constexpr float kNear = 5;
constexpr float kLeastSeen = 0.001F;
constexpr float kResponse = 14;
constexpr float kFastFactor = 4;
constexpr float kStopSpeed = 1;
constexpr float kDollyStep = 0.06F;

}  // namespace

Ray Ray::inside(const stagekit::Matrix& place) const {
    const stagekit::Matrix inverse = place.inverse();
    return {inverse.point(origin), inverse.direction(direction)};
}

Vec3 Camera::forward() const {
    return {-std::sin(yaw_) * std::cos(pitch_), std::sin(pitch_),
            -std::cos(yaw_) * std::cos(pitch_)};
}

Vec3 Camera::right() const { return {std::cos(yaw_), 0, -std::sin(yaw_)}; }

void Camera::look(float dx, float dy) {
    yaw_ -= dx * kLookSpeed;
    pitch_ = std::clamp(pitch_ - dy * kLookSpeed, -kMaxPitch, kMaxPitch);
}

void Camera::fly(const FlyInput& input, float seconds) {
    const Vec3 direction = forward() * input.forward + right() * input.right + Vec3{0, input.up, 0};
    const Vec3 target = stagekit::normalized(direction) * (speed_ * (input.fast ? kFastFactor : 1));
    const float blend = 1 - std::exp(-kResponse * seconds);
    velocity_ = velocity_ + (target - velocity_) * blend;
    if (!input.moving() && stagekit::length(velocity_) < kStopSpeed) {
        velocity_ = {};
    }
    eye_ = eye_ + velocity_ * seconds;
}

bool Camera::gliding() const { return stagekit::length(velocity_) > 0; }

void Camera::dolly(float amount) { eye_ = eye_ + forward() * (amount * speed_ * kDollyStep); }

void Camera::changeSpeed(float steps) {
    speed_ = std::clamp(speed_ * std::pow(1.15F, steps), 100.0F, 60000.0F);
}

void Camera::frame(const stagekit::Bounds& bounds) {
    const float radius = std::max(150.0F, stagekit::length(bounds.size()) / 2);
    eye_ = bounds.center() - forward() * (radius * 2);
    velocity_ = {};
}

void Camera::place(const Vec3& eye, float yaw, float pitch) {
    eye_ = eye;
    yaw_ = yaw;
    pitch_ = pitch;
    velocity_ = {};
}

void Camera::aim(const Vec3& eye, const Vec3& target) {
    const Vec3 ahead = stagekit::normalized(target - eye);
    place(eye, std::atan2(-ahead.x, -ahead.z), std::asin(std::clamp(ahead.y, -1.0F, 1.0F)));
}

float Camera::finest(float lines) const { return 2 / (focal() * lines); }

float Camera::focal() const { return 1 / std::tan(lens_ * std::numbers::pi_v<float> / 360); }

void Camera::move(const stagekit::Matrix& by) {
    const Vec3 side = by.direction(right());
    eye_ = by.point(eye_);
    velocity_ = by.direction(velocity_);
    yaw_ = std::atan2(-side.z, side.x);
}

CameraView Camera::view(float aspect) const {
    const Vec3 x = right();
    const Vec3 z = forward();
    const Vec3 y = stagekit::cross(x, z);
    const auto row = [&](const Vec3& axis, float scale) {
        return std::array{axis.x * scale, axis.y * scale, axis.z * scale,
                          -stagekit::dot(axis, eye_) * scale};
    };
    const auto across = row(x, focal() / aspect);
    const auto above = row(y, focal());
    const auto depth = row(z, 1);
    CameraView out;
    for (std::size_t column = 0; column < 4; ++column) {
        out.projection[column * 4] = across[column];
        out.projection[column * 4 + 1] = above[column];
        out.projection[column * 4 + 3] = depth[column];
    }
    out.projection[3 * 4 + 2] = kNear;
    out.rows = {{{x.x, x.y, x.z, 0}, {y.x, y.y, y.z, 0}, {-z.x, -z.y, -z.z, 0}}};
    out.eye = eye_;
    return out;
}

CameraView CameraView::within(const stagekit::Matrix& place) const {
    CameraView out = *this;
    out.eye = place.inverse().point(eye);
    for (std::size_t column = 0; column < 4; ++column) {
        const Vec3 axis = place.column(column);
        for (std::size_t row = 0; row < 4; ++row) {
            const float origin = column == 3 ? projection[12 + row] : 0;
            out.projection[column * 4 + row] = projection[row] * axis.x +
                                               projection[4 + row] * axis.y +
                                               projection[8 + row] * axis.z + origin;
        }
        for (std::size_t row = 0; column < 3 && row < rows.size(); ++row) {
            out.rows[row][column] = stagekit::dot({rows[row][0], rows[row][1], rows[row][2]}, axis);
        }
    }
    return out;
}

std::optional<ScreenPoint> CameraView::project(const Vec3& point) const {
    const float depth = along(3, point);
    if (depth < kNear) {
        return std::nullopt;
    }
    return ScreenPoint{along(0, point) / depth, along(1, point) / depth};
}

Vec3 CameraView::axis(std::size_t row) const {
    return {projection[row], projection[4 + row], projection[8 + row]};
}

float CameraView::along(std::size_t row, const Vec3& point) const {
    return stagekit::dot(axis(row), point) + projection[12 + row];
}

bool CameraView::sees(const Vec3& center, float radius) const {
    const float depth = along(3, center);
    const auto isInside = [&](std::size_t row) {
        const float reach = radius * std::hypot(1.0F, stagekit::length(axis(row)));
        return std::fabs(along(row, center)) <= depth + reach;
    };
    return isInside(0) && isInside(1) && radius * stagekit::length(axis(1)) >= depth * kLeastSeen;
}

Ray Camera::ray(float x, float y, float aspect) const {
    const Vec3 up = stagekit::cross(right(), forward());
    return {eye_, stagekit::normalized(forward() + right() * (x * aspect / focal()) +
                                       up * (y / focal()))};
}

}  // namespace stageforge
