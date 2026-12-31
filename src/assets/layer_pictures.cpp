#include "assets/layer_pictures.hpp"

#include <optional>
#include <set>
#include <utility>

#include "stagekit/utility/error.hpp"

namespace stageforge {

std::vector<LayerPicture> picturesOf(SurfaceLayers& layers) {
    std::vector<LayerPicture> out;
    const auto add = [&](std::optional<std::size_t>& picture, const LayerUv& uv, bool isColor) {
        if (picture) {
            out.push_back({&*picture, uv, isColor});
        }
    };
    const auto addPlaced = [&](std::optional<PlacedPicture>& placed, bool isColor) {
        if (placed) {
            out.push_back({&placed->picture, placed->uv, isColor});
        }
    };
    for (SurfaceLayer& layer : layers.layers) {
        add(layer.color, layer.uv, true);
        add(layer.normal, layer.uv, false);
        add(layer.detail, layer.uv, false);
        if (layer.weight) {
            addPlaced(layer.weight->picture, false);
        }
    }
    addPlaced(layers.weight.picture, false);
    addPlaced(layers.tint, true);
    return out;
}

std::size_t pictureCount(const stagekit::AssetMaterial& material) {
    std::set<std::pair<std::size_t, bool>> found;
    if (material.layers) {
        SurfaceLayers layers = *material.layers;
        for (const LayerPicture& one : picturesOf(layers)) {
            found.emplace(*one.picture, one.isColor);
        }
    }
    if (material.dirt) {
        found.emplace(material.dirt->picture.picture, true);
    }
    return found.size();
}

void requireDrawn(const LayerUv& uv) {
    if (uv.set >= kDrawnUvSets) {
        stagekit::fail("a material layer uses layout {} of {}", uv.set, kDrawnUvSets);
    }
}

void requireSound(const SurfaceLayers& layers) {
    if (layers.layers.empty() || layers.layers.size() > kMostLayers) {
        stagekit::fail("a material has {} layers, 1 to {} can be drawn", layers.layers.size(),
                       kMostLayers);
    }
    SurfaceLayers copy = layers;
    for (const LayerPicture& one : picturesOf(copy)) {
        requireDrawn(one.uv);
    }
}

}  // namespace stageforge
