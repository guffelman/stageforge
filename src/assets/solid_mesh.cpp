#include "assets/solid_mesh.hpp"

#include <array>
#include <cmath>

#include "scene/surface_kind.hpp"
#include "stagekit/stage/hidden_faces.hpp"

namespace stageforge {
namespace {

using stagekit::Color;
using stagekit::Vec3;

constexpr float kLift = 1.5F;
constexpr float kShade = 0.35F;
constexpr Vec3 kSun{0.45F, 0.8F, 0.4F};
constexpr std::uint8_t kSourceAlpha = 4;
constexpr std::uint8_t kInverseSourceAlpha = 5;

constexpr std::array<Color, 7> kColors{{
    {112, 176, 96, 110},
    {150, 160, 178, 130},
    {255, 64, 56, 185},
    {64, 140, 240, 120},
    {238, 92, 200, 190},
    {120, 60, 190, 170},
    {230, 210, 120, 70},
}};

Color shaded(Color color, const Vec3& normal) {
    const float light = 1 - kShade + kShade * std::abs(stagekit::dot(normal, kSun));
    for (std::size_t channel = 0; channel < 3; ++channel) {
        color[channel] =
            static_cast<std::uint8_t>(std::lround(static_cast<float>(color[channel]) * light));
    }
    return color;
}

}  // namespace

MeshData solidMesh(const stagekit::Collision& collision, const std::vector<bool>& hidden) {
    constexpr std::array<Color, 3> kCorners{{{255, 0, 0, 255}, {0, 255, 0, 255}, {0, 0, 0, 255}}};
    MeshData out;
    out.vertices.reserve(collision.triangles.size() * 3);
    for (std::size_t index = 0; index < collision.triangles.size(); ++index) {
        const stagekit::Triangle& triangle = collision.triangles[index];
        const Vec3 normal = triangle.normal();
        const SurfaceKind kind =
            surfaceKind(collision.surfaces.rows.at(triangle.surface), normal.y, hidden[index]);
        const Color color = shaded(kColors[static_cast<std::size_t>(kind)], normal);
        for (std::size_t corner = 0; corner < 3; ++corner) {
            const Vec3 position = triangle.corners[corner] + normal * kLift;
            MeshVertex& vertex = out.vertices.emplace_back();
            vertex.position = {position.x, position.y, position.z};
            vertex.normal = packNormal(normal);
            vertex.colors = {color, kCorners[corner]};
            out.bounds.add(position);
        }
    }
    constexpr std::uint32_t kPlainColor = 2;
    out.vertexMaterials.emplace_back().channels.fill(kPlainColor);
    out.pixelMaterials.emplace_back();
    out.batches.push_back({.count = out.vertices.size(),
                           .state = {.blend = 1,
                                     .source = kSourceAlpha,
                                     .target = kInverseSourceAlpha,
                                     .writesDepth = false},
                           .translucent = true});
    return out;
}

MeshData solidMesh(const stagekit::Room& room) {
    std::vector<const stagekit::Model*> drawn;
    for (const stagekit::ModelBatch& batch : room.models()) {
        drawn.push_back(&batch.model());
    }
    return solidMesh(room.collision(), stagekit::findHiddenFaces(room.collision(), drawn));
}

}  // namespace stageforge
