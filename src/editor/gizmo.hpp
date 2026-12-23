#pragma once

#include <array>
#include <optional>
#include <string_view>
#include <vector>

#include "render/instance.hpp"
#include "scene/camera.hpp"
#include "stagekit/formats/collision.hpp"

namespace stageforge {

inline constexpr std::array<stagekit::Vec3, 3> kAxes{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};

// mesh.frag picks its mode from the tint's alpha: below 2 it blends over the material.
inline constexpr float kSolidMode = 2;
inline constexpr float kWireMode = 3;

enum class Tool { Move, Turn, Scale };
inline constexpr std::array<std::string_view, 3> kToolNames{"move", "turn", "scale"};
[[nodiscard]] Tool readTool(std::string_view name);

enum class Handle { X, Y, Z, Center };

struct Gizmo {
    Tool tool = Tool::Move;
    stagekit::Vec3 center;
    float size = 100;
    float yaw = 0;
    bool allAxes = false;

    [[nodiscard]] std::optional<Handle> hit(const Ray& ray) const;
    [[nodiscard]] std::vector<Instance> instances(std::optional<Handle> active) const;
    [[nodiscard]] float along(Handle axis, const Ray& ray) const;
    [[nodiscard]] std::optional<float> angle(Handle axis, const Ray& ray) const;

private:
    [[nodiscard]] stagekit::Vec3 axisOf(std::size_t index) const;
    [[nodiscard]] bool hasRing(std::size_t index) const { return allAxes || index == 1; }
    [[nodiscard]] std::optional<Handle> hitRing(const Ray& ray) const;
    [[nodiscard]] std::optional<stagekit::Vec3> onRing(Handle axis, const Ray& ray) const;
    void addArrow(std::size_t index, const std::array<float, 4>& tint,
                  std::vector<Instance>& out) const;
    void addRing(std::size_t index, const std::array<float, 4>& tint,
                 std::vector<Instance>& out) const;
};

[[nodiscard]] stagekit::Vec3 rotate(const stagekit::Vec3& degrees, Handle axis, float by);

[[nodiscard]] Instance box(const stagekit::Vec3& center, const stagekit::Vec3& half,
                           const std::array<float, 4>& tint, float yawDegrees = 0,
                           float mode = kSolidMode);
[[nodiscard]] std::optional<float> hitBox(const Ray& ray, const stagekit::Vec3& center,
                                          const stagekit::Vec3& half, float yawDegrees = 0);
[[nodiscard]] std::optional<float> hitTriangle(const Ray& ray, const stagekit::Triangle& triangle);

}  // namespace stageforge
