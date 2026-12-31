#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "assets/room_mesh.hpp"

namespace stageforge {

enum class Corners : std::uint8_t { Full, Slim };

struct SlimVertex {
    std::array<float, 3> position;
    std::array<std::int8_t, 4> normal;
    stagekit::Vec2 uv;
    std::array<stagekit::Color, 2> colors;
};

struct ShortTriangles {
    std::vector<std::uint16_t> corners;
    std::vector<std::int32_t> firstVertices;
};

[[nodiscard]] Corners cornersOf(const MeshData& mesh, const Batch& batch);
[[nodiscard]] std::int32_t startOf(const MeshData& mesh, const Batch& batch);
[[nodiscard]] std::size_t vertexBytes(Corners corners);
[[nodiscard]] std::vector<SlimVertex> slimVertices(const MeshData& mesh);
[[nodiscard]] bool fitsShort(const MeshData& mesh);
[[nodiscard]] ShortTriangles shortTriangles(const MeshData& mesh);
[[nodiscard]] std::size_t drawnBytes(const MeshData& mesh);

}  // namespace stageforge
