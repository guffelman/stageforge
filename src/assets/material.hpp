#pragma once

#include <array>
#include <cstdint>
#include <optional>

#include "stagekit/formats/animation.hpp"
#include "stagekit/formats/model.hpp"

namespace stageforge {

using Float4 = std::array<float, 4>;
using Uint4 = std::array<std::uint32_t, 4>;

inline constexpr std::uint32_t kEnvironmentMap = 1;
inline constexpr std::uint32_t kScreenProjection = 2;
inline constexpr std::uint32_t kWorldProjection = 3;
inline constexpr std::uint32_t kNoSwap = 0b11100100;
inline constexpr std::size_t kCloudShadowMatrix = 1;
inline constexpr std::uint8_t kDepthAlways = 7;
inline constexpr std::uint32_t kNoMatrix = 0xFF;
// The first texture coordinate as it is, with no matrix.
inline constexpr std::uint32_t kPlainTexGen = 1U | 4U << 8 | kNoMatrix << 16;

// The colors a material takes from the room, by the MAxx in the names of the game's materials.
enum class Effect : std::uint32_t {
    None = 0,
    MA01 = 1,
    MA03 = 3,
    MA09 = 9,
    MA13 = 13,
    MA14 = 14,
    MA16 = 16,
    Grass = 100,
};

struct VertexMaterial {
    std::uint32_t texGenCount = 0;
    std::uint32_t mayaMatrices = 0;
    stagekit::Vec2 center;
    std::array<Float4, 2> matColor{};
    std::array<Float4, 2> ambColor{};
    Uint4 channels{};
    std::array<Uint4, 2> texGens{};
    std::array<Float4, 16> matrices{};
    std::array<Uint4, 2> projections{};
    std::array<Float4, 3> projector{};

    void setMatrix(std::size_t matrix, const stagekit::TextureTransform& transform);
    void setOffset(std::size_t matrix, const stagekit::Vec2& offset);
};
static_assert(sizeof(VertexMaterial) == 464);

struct PixelMaterial {
    std::uint32_t stageCount = 0;
    std::uint32_t alphaTest = 0;
    std::uint32_t fog = 0;
    Effect effect = Effect::None;
    std::array<Float4, 4> colors{};
    std::array<Float4, 4> konst{};
    Uint4 swaps{};
    std::array<Uint4, 16> stages{};
};
static_assert(sizeof(PixelMaterial) == 416);

struct RenderState {
    std::uint8_t blend = 0;
    std::uint8_t source = 0;
    std::uint8_t target = 0;
    std::uint8_t cull = 0;
    std::uint8_t depthTest = 3;
    bool writesDepth = true;

    auto operator<=>(const RenderState&) const = default;
};

[[nodiscard]] VertexMaterial vertexMaterial(const stagekit::Material& material);
[[nodiscard]] PixelMaterial pixelMaterial(const stagekit::Material& material);
[[nodiscard]] RenderState renderState(const stagekit::Material& material);
[[nodiscard]] bool isTranslucent(const stagekit::Material& material);
[[nodiscard]] std::optional<unsigned> effectNumber(const stagekit::Material& material);

}  // namespace stageforge
