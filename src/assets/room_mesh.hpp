#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "assets/material.hpp"
#include "assets/surface_layers.hpp"
#include "courage/game/game_data.hpp"
#include "stagekit/formats/collision.hpp"
#include "stagekit/formats/image.hpp"
#include "stagekit/formats/texture_pack.hpp"
#include "stagekit/plugin/asset.hpp"

namespace stageforge {

inline constexpr std::uint8_t kActorAmbient = 4;

struct MeshVertex {
    std::array<float, 3> position;
    std::array<std::int8_t, 4> normal;
    std::array<stagekit::Vec2, kDrawnUvSets> uvs;
    std::array<stagekit::Color, 2> colors;
    std::uint32_t bone;
};

struct TextureRef {
    std::optional<std::size_t> image;
    std::array<std::uint8_t, 2> wrap{1, 1};
};

enum class Layer : std::uint8_t { Solid, Decal, Blended, Glass };

namespace slot {
inline constexpr std::size_t kColor = 0;
inline constexpr std::size_t kGlow = 1;
inline constexpr std::size_t kShadow = 2;
inline constexpr std::size_t kNormal = 3;
inline constexpr std::size_t kSurface = 4;
inline constexpr std::size_t kMask = 5;
inline constexpr std::size_t kPalette = 6;
}  // namespace slot

struct PropFinish {
    Layer layer = Layer::Solid;
    stagekit::Finish kind = stagekit::Finish::Plain;
    bool isStrand = false;
    float rough = 1;
    float metal = 0;
    std::uint8_t paletteChannel = 0;
    bool fadesByCorner = false;
    stagekit::Vec3 middle;
};

struct Batch {
    std::size_t first = 0;
    std::size_t count = 0;
    std::size_t material = 0;
    std::size_t shape = 0;
    std::size_t joint = 0;
    std::size_t turn = 0;
    bool isDrawnLate = false;
    std::array<TextureRef, stagekit::kTextureSlots> textures{};
    RenderState state;
    bool translucent = false;
    std::uint8_t ambient = 0;
    std::string effect;
    std::array<float, 3> glow{};
    float cut = 0;
    stagekit::LeafCut leafCut;
    PropFinish finish;
    std::optional<SurfaceLayers> layers;
    std::uint32_t layerRule = 0;
    std::vector<std::size_t> layerImages;
    std::int32_t firstVertex = 0;
    std::size_t step = 0;
    SurfaceFade fade;
    stagekit::SurfaceRecolor recolor;
    std::optional<stagekit::SurfaceDirt> dirt;
};

struct UvAnimation {
    stagekit::Playback playback;
    std::vector<stagekit::TextureAnimation::Target> targets;
    std::vector<std::size_t> materials;
};

struct PictureSource {
    std::string key;
    float span = 0;
};

struct MeshData {
    std::vector<MeshVertex> vertices;
    std::size_t slimCount = 0;
    std::vector<std::uint32_t> triangles;
    std::vector<Batch> batches;
    std::vector<float> steps;
    std::vector<stagekit::Image> images;
    std::vector<std::size_t> imageContents;
    std::vector<PictureSource> sources;
    std::set<std::size_t> exactImages;
    std::map<std::size_t, std::vector<stagekit::Image>> cutImages;
    std::vector<stagekit::TextureKey> imageKeys;
    std::vector<VertexMaterial> vertexMaterials;
    std::vector<PixelMaterial> pixelMaterials;
    std::vector<std::string> materials;
    std::vector<UvAnimation> uvAnimations;
    std::vector<std::size_t> clouds;
    stagekit::Vec2 cloudDrift;
    stagekit::Bounds bounds;
    bool isForPlaces = false;

    void add(const stagekit::Model& model, const stagekit::Matrix& place, std::uint8_t ambient);
    void addUvAnimation(const stagekit::TextureAnimation& animation, std::size_t firstMaterial);
    void addRoomMoves(const stagekit::RoomAssets& room, const std::string& model,
                      std::size_t firstMaterial);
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
