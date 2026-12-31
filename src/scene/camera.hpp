#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include "stagekit/utility/math.hpp"

namespace stageforge {

using Mat4 = std::array<float, 16>;

struct Ray {
    stagekit::Vec3 origin;
    stagekit::Vec3 direction;

    [[nodiscard]] stagekit::Vec3 at(float distance) const { return origin + direction * distance; }
    [[nodiscard]] Ray inside(const stagekit::Matrix& place) const;
};

struct FlyInput {
    float forward = 0;
    float right = 0;
    float up = 0;
    bool fast = false;

    [[nodiscard]] bool moving() const { return forward != 0 || right != 0 || up != 0; }
};

struct ScreenPoint {
    float x = 0;
    float y = 0;
};

struct ScreenBox {
    ScreenPoint low;
    ScreenPoint high;

    [[nodiscard]] bool contains(const ScreenPoint& point) const {
        return point.x >= low.x && point.x <= high.x && point.y >= low.y && point.y <= high.y;
    }
};

struct CameraView {
    Mat4 projection{};
    std::array<std::array<float, 4>, 3> rows{};
    stagekit::Vec3 eye;

    [[nodiscard]] CameraView within(const stagekit::Matrix& place) const;
    [[nodiscard]] std::optional<ScreenPoint> project(const stagekit::Vec3& point) const;
    [[nodiscard]] bool sees(const stagekit::Vec3& center, float radius) const;
    bool operator==(const CameraView&) const = default;

private:
    [[nodiscard]] stagekit::Vec3 axis(std::size_t row) const;
    [[nodiscard]] float along(std::size_t row, const stagekit::Vec3& point) const;
};

inline constexpr float kUsualLens = 67.38F;

class Camera {
public:
    void look(float dx, float dy);
    void fly(const FlyInput& input, float seconds);
    void dolly(float amount);
    void changeSpeed(float steps);
    void frame(const stagekit::Bounds& bounds);
    void shift(const stagekit::Vec3& by) { eye_ = eye_ + by; }
    void place(const stagekit::Vec3& eye, float yaw, float pitch);
    void aim(const stagekit::Vec3& eye, const stagekit::Vec3& target);
    void move(const stagekit::Matrix& by);
    void setLens(float degrees) { lens_ = degrees; }

    [[nodiscard]] bool gliding() const;
    [[nodiscard]] const stagekit::Vec3& eye() const { return eye_; }
    [[nodiscard]] float yaw() const { return yaw_; }
    [[nodiscard]] float pitch() const { return pitch_; }
    [[nodiscard]] float lens() const { return lens_; }
    [[nodiscard]] float finest(float lines) const;
    [[nodiscard]] stagekit::Vec3 forward() const;
    [[nodiscard]] stagekit::Vec3 right() const;
    [[nodiscard]] CameraView view(float aspect) const;
    [[nodiscard]] Ray ray(float x, float y, float aspect) const;

private:
    [[nodiscard]] float focal() const;

    stagekit::Vec3 eye_{0, 500, 1500};
    stagekit::Vec3 velocity_;
    float yaw_ = 0;
    float pitch_ = -0.25F;
    float speed_ = 2500;
    float lens_ = kUsualLens;
};

}  // namespace stageforge
