#include "render/layer_rules.hpp"

#include <algorithm>
#include <bit>
#include <cstring>
#include <iterator>
#include <map>

#include "assets/layer_pictures.hpp"

namespace stageforge {
namespace {

constexpr std::uint32_t kHasColor = 1;
constexpr std::uint32_t kHasNormal = 2;
constexpr std::uint32_t kHasDetail = 4;
constexpr std::uint32_t kInvertsMask = 8;
constexpr std::uint32_t kTintFollowsMask = 16;
constexpr std::uint32_t kVertexByBrightness = 32;
constexpr std::uint32_t kPictureByBrightness = 64;
constexpr std::uint32_t kRises = 128;
constexpr std::uint32_t kStepHasPicture = 256;
constexpr std::uint32_t kStepClamps = 512;
constexpr std::uint32_t kStepInverts = 1024;
constexpr std::uint32_t kStepUsesAlpha = 2048;
constexpr std::uint32_t kStepSetShift = 12;

constexpr std::uint32_t kIsStacked = 1;
constexpr std::uint32_t kHasWeight = 2;
constexpr std::uint32_t kHasTint = 4;
constexpr std::uint32_t kWeightClamps = 16;
constexpr std::uint32_t kTintClamps = 32;
constexpr std::uint32_t kInvertsWeight = 128;
constexpr std::uint32_t kUsesLayerAlpha = 256;
constexpr std::uint32_t kAnyRises = 512;
constexpr std::uint32_t kDropsClear = 1024;
constexpr std::uint32_t kIsSteps = 2048;
constexpr std::uint32_t kNoPicture = 255;

constexpr std::size_t kRuleWords = sizeof(LayersRule) / sizeof(std::uint32_t);
static_assert(kRuleWords == 136);

std::uint32_t mark(bool isSet, std::uint32_t bit) { return isSet ? bit : 0; }

std::uint32_t columnOf(const SurfaceLayer& layer, std::size_t usual) {
    const stagekit::PaletteColumn column =
        layer.paletteColumn.value_or(stagekit::PaletteColumn{0, usual});
    return static_cast<std::uint32_t>(column.set * 4 + std::min(column.channel, std::size_t{3}));
}

class Slots {
public:
    explicit Slots(const Batch& batch) : images_(layerImagesOf(batch)) {}

    [[nodiscard]] std::uint32_t at(std::optional<std::size_t> image, std::uint32_t part) const {
        const auto found = image ? std::ranges::find(images_, *image) : images_.end();
        const std::uint32_t slot = found == images_.end()
                                       ? kNoPicture
                                       : static_cast<std::uint32_t>(found - images_.begin());
        return slot << (8 * part);
    }

private:
    std::vector<std::size_t> images_;
};

std::optional<std::size_t> imageOf(const std::optional<PlacedPicture>& placed) {
    return placed ? std::optional(placed->picture) : std::nullopt;
}

void addStep(LayerRule& rule, const LayerWeight& weight) {
    if (weight.picture) {
        rule.stepPlace = placeOf(weight.picture->uv);
        rule.marks[0] |= kStepHasPicture | mark(weight.picture->clamps, kStepClamps) |
                         static_cast<std::uint32_t>(weight.picture->uv.set) << kStepSetShift;
    }
    rule.marks[0] |=
        mark(weight.inverts, kStepInverts) | mark(weight.usesLayerAlpha, kStepUsesAlpha);
    rule.channels = weight.channels;
    rule.weigh = {weightSpread(weight), 0, 0, 0};
}

LayerRule ruleOf(const SurfaceLayer& layer, const Slots& slots) {
    const LayerHeight height = layer.height.value_or(LayerHeight{});
    const LayerWeight weight = layer.weight.value_or(LayerWeight{});
    LayerRule out{
        .place = placeOf(layer.uv),
        .tints = {layer.vertexTint.strength, layer.vertexTint.amount, layer.pictureTint.strength,
                  layer.pictureTint.amount},
        .height = {height.from, height.scale, heightPower(height), layer.paletteAmount},
        .marks = {
            mark(layer.color.has_value(), kHasColor) | mark(layer.normal.has_value(), kHasNormal) |
                mark(layer.detail.has_value(), kHasDetail) | mark(layer.invertsMask, kInvertsMask) |
                mark(layer.tintFollowsMask, kTintFollowsMask) |
                mark(layer.vertexTint.way == TintWay::Brightness, kVertexByBrightness) |
                mark(layer.pictureTint.way == TintWay::Brightness, kPictureByBrightness) |
                mark(layer.height.has_value(), kRises),
            layer.uv.set, 0,
            slots.at(layer.color, 0) | slots.at(layer.normal, 1) | slots.at(layer.detail, 2) |
                slots.at(imageOf(weight.picture), 3)}};
    addStep(out, weight);
    return out;
}

}  // namespace

bool hasRule(const Batch& batch) { return batch.layers || batch.fade.height; }

std::array<float, 4> placeOf(const LayerUv& uv) {
    return {uv.repeat.u, uv.repeat.v, uv.offset.u, uv.offset.v};
}

std::vector<std::size_t> layerImagesOf(const Batch& batch) {
    std::vector<std::size_t> out;
    if (!batch.layers) {
        return out;
    }
    const auto add = [&](std::size_t image) {
        if (std::ranges::find(out, image) == out.end()) {
            out.push_back(image);
        }
    };
    SurfaceLayers layers = *batch.layers;
    for (const LayerPicture& one : picturesOf(layers)) {
        add(*one.picture);
    }
    if (batch.dirt) {
        add(batch.dirt->picture.picture);
    }
    return out;
}

LayersRule rulesOf(const Batch& batch) {
    const SurfaceLayers& layers = *batch.layers;
    const Slots slots(batch);
    LayersRule out;
    std::ranges::transform(layers.layers, out.layers.begin(),
                           [&](const SurfaceLayer& layer) { return ruleOf(layer, slots); });
    std::uint32_t& marks = out.marks[0];
    const auto put = [&](const std::optional<PlacedPicture>& from, std::array<float, 4>& place,
                         std::uint32_t& set, std::uint32_t has, std::uint32_t clamps) {
        if (from) {
            place = placeOf(from->uv);
            set = from->uv.set;
            marks |= has | mark(from->clamps, clamps);
        }
    };
    const LayerWeight& weight = layers.weight;
    put(weight.picture, out.weightPlace, out.sets[0], kHasWeight, kWeightClamps);
    put(layers.tint, out.tintPlace, out.sets[1], kHasTint, kTintClamps);
    out.marks[2] =
        slots.at(imageOf(weight.picture), 0) | slots.at(imageOf(layers.tint), 1) |
        slots.at(batch.dirt ? std::optional(batch.dirt->picture.picture) : std::nullopt, 2);
    out.sets[3] = static_cast<std::uint32_t>(layers.layers.size());
    out.channels = weight.channels;
    out.weigh = {weightSpread(weight), weight.strength, weight.offset, 0};
    marks |=
        mark(layers.mix == LayerMix::Stacked, kIsStacked) | mark(weight.inverts, kInvertsWeight) |
        mark(weight.usesLayerAlpha, kUsesLayerAlpha) |
        mark(batch.finish.layer == Layer::Decal && layers.layers.size() > 1, kDropsClear) |
        mark(layers.mix == LayerMix::Steps && layers.layers.size() > 1, kIsSteps) |
        mark(std::ranges::any_of(
                 layers.layers, [](const SurfaceLayer& layer) { return layer.height.has_value(); }),
             kAnyRises);
    return out;
}

std::vector<std::uint32_t> ruleWords(const MeshData& mesh) {
    std::vector<LayersRule> rules;
    std::vector<std::uint32_t> palettes;
    std::map<std::size_t, std::size_t> starts;
    const auto count = static_cast<std::size_t>(std::ranges::count_if(mesh.batches, hasRule));
    for (const Batch& batch : mesh.batches) {
        if (!hasRule(batch)) {
            continue;
        }
        if (!batch.layers) {
            rules.emplace_back().weightPlace = placeOf(batch.fade.height->picture.uv);
            continue;
        }
        LayersRule& rule = rules.emplace_back(rulesOf(batch));
        const std::optional<std::size_t> palette = batch.textures[slot::kPalette].image;
        if (!palette) {
            continue;
        }
        const stagekit::Image& image = mesh.images.at(*palette);
        const auto [start, isNew] =
            starts.try_emplace(*palette, count * kRuleWords + palettes.size());
        if (isNew) {
            std::ranges::transform(
                image.pixels, std::back_inserter(palettes),
                [](const stagekit::Color& color) { return std::bit_cast<std::uint32_t>(color); });
        }
        for (std::size_t at = 0; at < batch.layers->layers.size(); ++at) {
            rule.layers[at].marks[2] =
                columnOf(batch.layers->layers[at], batch.finish.paletteChannel);
        }
        rule.sets[2] = static_cast<std::uint32_t>(start->second);
        rule.marks[1] = static_cast<std::uint32_t>(image.width) |
                        static_cast<std::uint32_t>(image.height) << 16U;
    }
    std::vector<std::uint32_t> out(rules.size() * kRuleWords);
    std::memcpy(out.data(), rules.data(), out.size() * sizeof(std::uint32_t));
    out.insert(out.end(), palettes.begin(), palettes.end());
    return out;
}

}  // namespace stageforge
