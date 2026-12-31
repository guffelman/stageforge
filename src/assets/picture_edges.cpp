#include "assets/picture_edges.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace stageforge {
namespace {

using stagekit::Vec2;

constexpr float kSlack = 1.0F / 512;
constexpr std::uint8_t kClamp = 0;

struct UvRange {
    Vec2 low;
    Vec2 high;
};

UvRange rangeOf(std::span<const MeshVertex> vertices, std::span<const std::uint32_t> triangles,
                std::size_t set) {
    UvRange out{vertices[triangles.front()].uvs[set], vertices[triangles.front()].uvs[set]};
    for (const std::uint32_t corner : triangles) {
        const Vec2& at = vertices[corner].uvs[set];
        out.low = {std::min(out.low.u, at.u), std::min(out.low.v, at.v)};
        out.high = {std::max(out.high.u, at.u), std::max(out.high.v, at.v)};
    }
    return out;
}

bool staysInside(float low, float high, float repeat, float offset) {
    const auto [least, most] = std::minmax({low * repeat + offset, high * repeat + offset});
    return least >= -kSlack && most <= 1 + kSlack;
}

std::array<bool, 2> staysInside(const UvRange& range, const LayerUv& uv) {
    return {staysInside(range.low.u, range.high.u, uv.repeat.u, uv.offset.u),
            staysInside(range.low.v, range.high.v, uv.repeat.v, uv.offset.v)};
}

void hold(Batch& batch, std::span<const MeshVertex> vertices,
          std::span<const std::uint32_t> triangles) {
    if (triangles.empty()) {
        return;
    }
    const auto isInside = staysInside(rangeOf(vertices, triangles, 0), {});
    for (TextureRef& texture : batch.textures) {
        for (std::size_t side = 0; side < isInside.size(); ++side) {
            texture.wrap[side] = isInside[side] ? kClamp : texture.wrap[side];
        }
    }
    const auto holdPlaced = [&](PlacedPicture& placed) {
        const auto holds = staysInside(rangeOf(vertices, triangles, placed.uv.set), placed.uv);
        placed.clamps = placed.clamps || (holds[0] && holds[1]);
    };
    if (batch.dirt) {
        holdPlaced(batch.dirt->picture);
    }
    if (batch.fade.height) {
        holdPlaced(batch.fade.height->picture);
    }
    if (!batch.layers) {
        return;
    }
    for (SurfaceLayer& layer : batch.layers->layers) {
        if (layer.weight && layer.weight->picture) {
            holdPlaced(*layer.weight->picture);
        }
    }
    for (auto* placed : {&batch.layers->weight.picture, &batch.layers->tint}) {
        if (*placed) {
            holdPlaced(**placed);
        }
    }
}

}  // namespace

void holdEdges(MeshData& mesh) {
    for (Batch& batch : mesh.batches) {
        hold(batch, mesh.vertices, std::span(mesh.triangles).subspan(batch.first, batch.count));
    }
}

}  // namespace stageforge
