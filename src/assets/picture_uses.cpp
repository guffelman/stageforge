#include "assets/picture_uses.hpp"

#include <algorithm>
#include <optional>

namespace stageforge {

float pictureCut(const Batch& batch) { return batch.leafCut.wholeWhenSmall ? 0 : batch.cut; }

std::vector<PictureUse> usesOf(const Batch& batch) {
    std::vector<PictureUse> out;
    const auto use = [&](std::optional<std::size_t> picture, const LayerUv& uv = {},
                         float cut = 0) {
        if (picture) {
            out.push_back({.picture = *picture, .uv = uv, .cut = cut});
        }
    };
    const auto usePlaced = [&](const std::optional<PlacedPicture>& placed) {
        if (placed) {
            use(placed->picture, placed->uv);
        }
    };
    if (const auto& palette = batch.textures[slot::kPalette].image) {
        out.push_back({.picture = *palette, .isWhole = true});
    }
    if (batch.dirt) {
        use(batch.dirt->picture.picture, batch.dirt->picture.uv);
    }
    if (batch.fade.height && batch.fade.steepness > 0) {
        usePlaced(batch.fade.height->picture);
    }
    if (!batch.layers) {
        use(batch.textures[slot::kColor].image, {}, pictureCut(batch));
        use(batch.textures[slot::kMask].image);
        use(batch.textures[slot::kSurface].image);
        return out;
    }
    for (const SurfaceLayer& layer : batch.layers->layers) {
        use(layer.color, layer.uv);
        use(layer.detail, layer.uv);
        if (layer.weight) {
            usePlaced(layer.weight->picture);
        }
    }
    usePlaced(batch.layers->weight.picture);
    if (std::ranges::any_of(batch.layers->layers, [](const SurfaceLayer& layer) {
            return layer.pictureTint.amount > 0;
        })) {
        usePlaced(batch.layers->tint);
    }
    return out;
}

}  // namespace stageforge
