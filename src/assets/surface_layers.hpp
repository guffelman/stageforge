#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "stagekit/plugin/surface_layers.hpp"

namespace stageforge {

using stagekit::LayerHeight;
using stagekit::LayerMix;
using stagekit::LayerTint;
using stagekit::LayerUv;
using stagekit::LayerWeight;
using stagekit::PlacedPicture;
using stagekit::SurfaceFade;
using stagekit::SurfaceLayer;
using stagekit::SurfaceLayers;
using stagekit::TintWay;

inline constexpr std::size_t kMostLayers = 4;
inline constexpr std::uint32_t kMostLayerPictures = 15;
inline constexpr std::size_t kDrawnUvSets = 4;

[[nodiscard]] inline float heightPower(const LayerHeight& height) {
    return 20 - 19 * std::clamp((height.softness - 0.2F) * 1.754F, 0.0F, 1.0F);
}

[[nodiscard]] inline float weightSpread(const LayerWeight& weight) {
    return 1 / std::max(weight.softness * weight.softness, 0.001F);
}

}  // namespace stageforge
