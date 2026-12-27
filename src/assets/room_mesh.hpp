#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "assets/material.hpp"
#include "courage/game/game_data.hpp"
#include "stagekit/formats/collision.hpp"
#include "stagekit/formats/image.hpp"
#include "stagekit/formats/texture_pack.hpp"

namespace stageforge {

inline constexpr std::uint8_t kActorAmbient = 4;

struct MeshVertex {
    std::array<float, 3> position;
    std::array<std::int8_t, 4> normal;
    std::array<stagekit::Vec2, 4> uvs;
    std::array<stagekit::Color, 2> colors;
    std::uint32_t bone;
};

struct TextureRef {
    std::optional<std::size_t> image;
    std::array<std::uint8_t, 2> wrap{1, 1};
};

struct Batch {
    std::size_t first = 0;
    std::size_t count = 0;
    std::size_t material = 0;
    std::size_t shape = 0;
    std::array<TextureRef, stagekit::kTextureSlots> textures{};
    RenderState state;
    bool translucent = false;
    std::uint8_t ambient = 0;
    std::string effect;
    std::array<float, 3> glow{};
    float cut = 0;
};

struct UvAnimation {
    stagekit::Playback playback;
    std::vector<stagekit::TextureAnimation::Target> targets;
    std::vector<std::size_t> materials;
};

struct MeshData {
    std::vector<MeshVertex> vertices;
    std::vector<std::uint32_t> triangles;
    std::vector<Batch> batches;
    std::vector<stagekit::Image> images;
    std::vector<stagekit::TextureKey> imageKeys;
    std::vector<VertexMaterial> vertexMaterials;
    std::vector<PixelMaterial> pixelMaterials;
    std::vector<std::string> materials;
    std::vector<UvAnimation> uvAnimations;
    std::vector<std::size_t> clouds;
    stagekit::Vec2 cloudDrift;
    stagekit::Bounds bounds;

    void add(const stagekit::Model& model, const stagekit::Matrix& place, std::uint8_t ambient);
    void addUvAnimation(const stagekit::TextureAnimation& animation, std::size_t firstMaterial);
};

struct RoomData {
    unsigned room = 0;
    MeshData mesh;
    stagekit::Collision collision;
    MeshData solid;
};

[[nodiscard]] std::array<std::int8_t, 4> packNormal(const stagekit::Vec3& normal);
[[nodiscard]] MeshData cube();
[[nodiscard]] RoomData makeRoom(const stagekit::RoomAssets& assets, unsigned room,
                                const stagekit::Placement& place);
[[nodiscard]] RoomData loadRoom(stagekit::GameData& game, const std::string& stage, unsigned room,
                                const stagekit::Placement& place);

}  // namespace stageforge
