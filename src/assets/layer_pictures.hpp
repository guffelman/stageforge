#pragma once

#include <cstddef>
#include <vector>

#include "assets/surface_layers.hpp"
#include "stagekit/plugin/asset.hpp"

namespace stageforge {

struct LayerPicture {
    std::size_t* picture = nullptr;
    LayerUv uv;
    bool isColor = false;
};

[[nodiscard]] std::vector<LayerPicture> picturesOf(SurfaceLayers& layers);
[[nodiscard]] std::size_t pictureCount(const stagekit::AssetMaterial& material);
void requireDrawn(const LayerUv& uv);
void requireSound(const SurfaceLayers& layers);

}  // namespace stageforge
