#include "assets/corner_pack.hpp"

#include <algorithm>
#include <iterator>
#include <span>
#include <utility>

namespace stageforge {
namespace {

constexpr std::uint32_t kMostShort = 65534;

std::pair<std::uint32_t, std::uint32_t> reachOf(const MeshData& mesh, const Batch& batch) {
    if (batch.count == 0) {
        return {0, 0};
    }
    const auto [least, most] =
        std::ranges::minmax(std::span(mesh.triangles).subspan(batch.first, batch.count));
    return {least, most};
}

}  // namespace

Corners cornersOf(const MeshData& mesh, const Batch& batch) {
    return mesh.isForPlaces && !batch.layers && !batch.dirt && !batch.fade.height ? Corners::Slim
                                                                                  : Corners::Full;
}

std::int32_t startOf(const MeshData& mesh, const Batch& batch) {
    return cornersOf(mesh, batch) == Corners::Slim ? 0 : -static_cast<std::int32_t>(mesh.slimCount);
}

std::size_t vertexBytes(Corners corners) {
    return corners == Corners::Slim ? sizeof(SlimVertex) : sizeof(MeshVertex);
}

std::vector<SlimVertex> slimVertices(const MeshData& mesh) {
    std::vector<SlimVertex> out;
    out.reserve(mesh.slimCount);
    std::ranges::transform(std::span(mesh.vertices).first(mesh.slimCount), std::back_inserter(out),
                           [](const MeshVertex& from) {
                               return SlimVertex{from.position, from.normal, from.uvs[0],
                                                 from.colors};
                           });
    return out;
}

bool fitsShort(const MeshData& mesh) {
    return mesh.isForPlaces && std::ranges::all_of(mesh.batches, [&](const Batch& batch) {
               const auto [least, most] = reachOf(mesh, batch);
               return most - least <= kMostShort;
           });
}

ShortTriangles shortTriangles(const MeshData& mesh) {
    ShortTriangles out;
    out.corners.resize(mesh.triangles.size());
    for (const Batch& batch : mesh.batches) {
        const std::uint32_t least = reachOf(mesh, batch).first;
        out.firstVertices.push_back(static_cast<std::int32_t>(least) + startOf(mesh, batch));
        std::ranges::transform(
            std::span(mesh.triangles).subspan(batch.first, batch.count),
            out.corners.begin() + static_cast<std::ptrdiff_t>(batch.first),
            [&](std::uint32_t corner) { return static_cast<std::uint16_t>(corner - least); });
    }
    return out;
}

std::size_t drawnBytes(const MeshData& mesh) {
    return mesh.slimCount * sizeof(SlimVertex) +
           (mesh.vertices.size() - mesh.slimCount) * sizeof(MeshVertex) +
           mesh.triangles.size() *
               (fitsShort(mesh) ? sizeof(std::uint16_t) : sizeof(std::uint32_t));
}

}  // namespace stageforge
