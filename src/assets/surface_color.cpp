#include "assets/surface_color.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "assets/cover_levels.hpp"
#include "assets/picture_uses.hpp"
#include "scene/own_look.hpp"

namespace stageforge {
namespace {

using stagekit::Image;
using stagekit::Vec2;

constexpr float kGamma = 2.2F;
constexpr std::size_t kSteps = 1024;
constexpr float kLeastHeight = 0.01F;
constexpr float kHeightCut = 0.001F;
constexpr float kLowestCover = 0.0001F;
constexpr float kClearLayer = 0.025F;

float clamped(float value) { return std::clamp(value, 0.0F, 1.0F); }

float linear(float shown) {
    static const auto kTable = [] {
        std::array<float, kSteps + 2> out{};
        for (std::size_t step = 0; step < out.size(); ++step) {
            out[step] = std::pow(static_cast<float>(step) / kSteps, kGamma);
        }
        return out;
    }();
    const float place = clamped(shown) * kSteps;
    const auto step = static_cast<std::size_t>(place);
    return std::lerp(kTable[step], kTable[step + 1], place - static_cast<float>(step));
}

float brightness(const Texel& color) {
    return 0.2125F * color[0] + 0.7154F * color[1] + 0.0721F * color[2];
}

struct Between {
    int before = 0;
    int after = 0;
    float share = 0;
};

Between texelsAt(float place, int size, bool clamps) {
    if (!std::isfinite(place)) {
        return {};
    }
    const float turn = clamps ? clamped(place) : place - std::floor(place);
    const float middle = turn * static_cast<float>(size) - 0.5F;
    const float first = std::floor(middle);
    const auto at = [&](int texel) {
        return clamps ? std::clamp(texel, 0, size - 1) : (texel + size) % size;
    };
    const int before = static_cast<int>(first);
    return {at(before), at(before + 1), middle - first};
}

float remainder(float a, float b, float c) { return clamped(1 - a - b - c); }

float tintedBy(const LayerTint& tint, float color, float level, float by) {
    return tint.way == TintWay::Multiply ? clamped(by * tint.strength * color)
                                         : by * tint.strength * level;
}

Texel between(const Texel& from, const Texel& to, float share) {
    Texel out;
    for (std::size_t channel = 0; channel < out.size(); ++channel) {
        out[channel] = std::lerp(from[channel], to[channel], share);
    }
    return out;
}

float shareAt(const LayerWeight& weight, const Texel& seen, float corner) {
    float mask = 0;
    for (std::size_t channel = 0; channel < seen.size(); ++channel) {
        mask += seen[channel] * weight.channels[channel];
    }
    mask = weight.inverts ? 1 - mask : mask;
    const float wide = clamped(corner * (1 + mask));
    const float spread = weightSpread(weight);
    return clamped(wide / std::fmax(wide + spread * (1 - wide), kLeastHeight));
}

float overlaid(float color, float by) {
    return by < 0.5F ? 2 * by * color : 1 - 2 * (1 - by) * (1 - color);
}

}  // namespace

PictureLevels::Levels::Levels(const Image& full, float cut) : full_(&full) {
    if (cut > 0) {
        images_ = coverLevels(full, cut);
    } else {
        addSmaller(full);
    }
}

PictureLevels::Levels::Levels(std::vector<Image> images, bool isReduced)
    : images_(std::move(images)), isReduced_(isReduced) {
    addSmaller(Image(images_.back()));
}

void PictureLevels::Levels::addSmaller(const Image& last) {
    int width = last.width / 2;
    int height = last.height / 2;
    while (width > 0 && height > 0) {
        Image next = (images_.empty() ? last : images_.back()).scaled(width, height);
        images_.push_back(std::move(next));
        width /= 2;
        height /= 2;
    }
}

std::size_t PictureLevels::Levels::bytes() const {
    std::size_t out = sizeof(Levels) + images_.capacity() * sizeof(Image);
    for (const Image& image : images_) {
        out += image.pixels.capacity() * sizeof(stagekit::Color);
    }
    return out;
}

bool PictureLevels::has(const Image& image) const {
    const auto found = levels_.lower_bound({&image, 0.0F});
    return found != levels_.end() && found->first.first == &image;
}

bool PictureLevels::has(const Image& image, float cut) const {
    return levels_.contains({&image, cut});
}

const PictureLevels::Levels& PictureLevels::of(const Image& image, float cut) const {
    return *levels_.at({&image, cut});
}

void PictureLevels::put(const Image& image, float cut, std::shared_ptr<const Levels> levels) {
    levels_.insert_or_assign({&image, cut}, std::move(levels));
}

void PictureLevels::add(const MeshData& mesh) {
    for (const Batch& batch : mesh.batches) {
        for (const PictureUse& use : usesOf(batch)) {
            const Image& image = mesh.images.at(use.picture);
            if (!image.pixels.empty() && !levels_.contains({&image, use.cut})) {
                put(image, use.cut, std::make_shared<const Levels>(image, use.cut));
            }
        }
    }
}

void SurfaceColor::Source::setDetail(const std::array<float, 4>& uvAreaPerPixel) {
    if (levels == nullptr) {
        return;
    }
    const Image& full = (*levels)[0];
    const float texels = uvAreaPerPixel[uv.set] * std::fabs(uv.repeat.u * uv.repeat.v) *
                         static_cast<float>(full.width) * static_cast<float>(full.height);
    const float level = 0.5F * std::log2(std::fmax(texels, 1.0F));
    now = &(*levels)[std::min(static_cast<std::size_t>(level + 0.5F), levels->size() - 1)];
}

Texel SurfaceColor::Source::at(const SurfacePoint& point) const {
    if (now == nullptr) {
        return {1, 1, 1, 1};
    }
    const Vec2& from = point.uvs[uv.set];
    const Between x = texelsAt(from.u * uv.repeat.u + uv.offset.u, now->width, clamps[0]);
    const Between y = texelsAt(from.v * uv.repeat.v + uv.offset.v, now->height, clamps[1]);
    const std::array<const stagekit::Color*, 4> texels{
        &now->at(x.before, y.before), &now->at(x.after, y.before), &now->at(x.before, y.after),
        &now->at(x.after, y.after)};
    const std::array<float, 4> shares{(1 - x.share) * (1 - y.share), x.share * (1 - y.share),
                                      (1 - x.share) * y.share, x.share * y.share};
    Texel out{};
    for (std::size_t texel = 0; texel < texels.size(); ++texel) {
        for (std::size_t channel = 0; channel < out.size(); ++channel) {
            out[channel] += shares[texel] / 255 * static_cast<float>((*texels[texel])[channel]);
        }
    }
    return out;
}

Texel SurfaceColor::Source::colorAt(const SurfacePoint& point) const {
    const Texel shown = at(point);
    return {linear(shown[0]), linear(shown[1]), linear(shown[2]), shown[3]};
}

SurfaceColor::SurfaceColor(const MeshData& mesh, const Batch& batch, const Texel& ownLook,
                           const PictureLevels& levels)
    : own_{ownLook[0], ownLook[1], ownLook[2]},
      ownShare_(batch.recolor.amount * strengthOf(ownLook)),
      recolor_(batch.recolor),
      isLeaf_(batch.finish.kind == stagekit::Finish::Leaf),
      paletteRow_(paletteRowOf(ownLook)),
      paletteChannel_(batch.finish.paletteChannel),
      fade_(batch.fade),
      cut_(batch.layers ? 0 : batch.cut),
      leafCut_(batch.leafCut),
      cutsByEdge_(cut_ > 0 && batch.finish.layer == Layer::Decal),
      fadesByCorner_(batch.finish.fadesByCorner),
      dropsClear_(batch.finish.layer == Layer::Decal),
      dirt_(batch.dirt.value_or(stagekit::SurfaceDirt{})) {
    const auto source = [&](std::optional<std::size_t> picture, const LayerUv& uv,
                            std::array<bool, 2> clamps, float cut = 0) {
        Source out{.uv = uv, .clamps = clamps};
        if (picture && levels.has(mesh.images.at(*picture), cut)) {
            out.levels = &levels.of(mesh.images[*picture], cut);
            out.now = &(*out.levels)[0];
        }
        return out;
    };
    const auto placed = [&](const std::optional<PlacedPicture>& from) {
        return from ? source(from->picture, from->uv, {from->clamps, from->clamps}) : Source{};
    };
    if (const auto& picture = batch.textures[slot::kPalette].image;
        picture && levels.has(mesh.images.at(*picture), 0)) {
        palette_ = &levels.of(mesh.images[*picture])[0];
    }
    if (batch.dirt) {
        dirtPicture_ = placed(dirt_.picture);
    }
    if (fade_.height) {
        fadeHeight_ = placed(fade_.height->picture);
    }
    if (!batch.layers) {
        const auto textured = [&](std::size_t slot, float cut) {
            const auto& [image, wrap] = batch.textures[slot];
            return source(image, {}, {wrap[0] == 0, wrap[1] == 0}, cut);
        };
        color_ = textured(slot::kColor, pictureCut(batch));
        mask_ = textured(slot::kMask, 0);
        surface_ = textured(slot::kSurface, 0);
        return;
    }
    mix_ = batch.layers->mix;
    weight_ = batch.layers->weight;
    for (const SurfaceLayer& layer : batch.layers->layers) {
        layers_.push_back({layer, source(layer.color, layer.uv, {}),
                           source(layer.detail, layer.uv, {}),
                           layer.weight ? placed(layer.weight->picture) : Source{}});
    }
    weightPicture_ = placed(weight_.picture);
    tint_ = placed(batch.layers->tint);
}

SurfacePoint SurfaceColor::corner(const MeshVertex& vertex) const {
    SurfacePoint out{.uvs = vertex.uvs};
    for (std::size_t set = 0; set < out.colors.size(); ++set) {
        for (std::size_t channel = 0; channel < 4; ++channel) {
            out.colors[set][channel] = static_cast<float>(vertex.colors[set][channel]) / 255;
        }
    }
    if (!layers_.empty()) {
        for (std::size_t channel = 0; channel < 3; ++channel) {
            out.colors[0][channel] = linear(out.colors[0][channel]);
        }
    }
    if (palette_ != nullptr) {
        const stagekit::PaletteColumn usual{layers_.empty() ? std::size_t{1} : 0, paletteChannel_};
        for (std::size_t layer = 0; layer < std::max<std::size_t>(layers_.size(), 1); ++layer) {
            const stagekit::PaletteColumn source =
                layers_.empty() ? usual : layers_[layer].rule.paletteColumn.value_or(usual);
            const std::uint8_t column = vertex.colors.at(source.set).at(source.channel);
            const stagekit::Color& color =
                palette_->at(std::min<int>(column, palette_->width - 1),
                             std::min(paletteRow_, palette_->height - 1));
            for (std::size_t channel = 0; channel < 3; ++channel) {
                out.palettes[layer][channel] = linear(static_cast<float>(color[channel]) / 255);
            }
        }
    }
    return out;
}

void SurfaceColor::setDetail(const std::array<float, 4>& uvAreaPerPixel) {
    for (Source* source :
         {&color_, &mask_, &surface_, &weightPicture_, &tint_, &dirtPicture_, &fadeHeight_}) {
        source->setDetail(uvAreaPerPixel);
    }
    for (LayerSource& layer : layers_) {
        layer.color.setDetail(uvAreaPerPixel);
        layer.detail.setDetail(uvAreaPerPixel);
        layer.weight.setDetail(uvAreaPerPixel);
    }
}

SurfaceColor::Weights SurfaceColor::shares(const SurfacePoint& point, const Texels& details) const {
    const Texel& own = point.colors[1];
    const Texel seen = weight_.picture ? weightPicture_.at(point) : Texel{};
    const float ownShare = weight_.picture ? own[3] : 1;
    Weights out{};
    const std::size_t last = layers_.size() - 1;
    for (std::size_t layer = 0; layer < last; ++layer) {
        out[layer] = std::lerp(seen[layer], own[layer], ownShare);
    }
    const auto rest = [&](const Texel& from) {
        return remainder(last > 0 ? from[0] : 0, last > 1 ? from[1] : 0, last > 2 ? from[2] : 0);
    };
    out[last] = std::lerp(rest(seen), rest(own), ownShare);

    const bool rises = std::ranges::any_of(
        layers_, [](const LayerSource& layer) { return layer.rule.height.has_value(); });
    return rises ? raised(out, details) : out;
}

SurfaceColor::Weights SurfaceColor::raised(const Weights& flat, const Texels& details) const {
    Weights out{};
    float highest = 0;
    for (std::size_t layer = 0; layer < layers_.size(); ++layer) {
        const LayerHeight height = layers_[layer].rule.height.value_or(LayerHeight{});
        const float rise =
            std::fmax((details[layer][2] - height.from) * height.scale, kLeastHeight);
        out[layer] = clamped(rise * flat[layer]);
        highest = std::fmax(highest, out[layer]);
    }
    if (highest <= 0) {
        return flat;
    }
    float total = 0;
    for (std::size_t layer = 0; layer < layers_.size(); ++layer) {
        const LayerHeight height = layers_[layer].rule.height.value_or(LayerHeight{});
        const float power = heightPower(height);
        out[layer] = std::fmax(std::pow(out[layer] / highest, power) - kHeightCut, 0.0F);
        total += out[layer];
    }
    float risen = 0;
    for (std::size_t layer = 0; layer < layers_.size(); ++layer) {
        out[layer] = layers_[layer].rule.height ? out[layer] / total : 0;
        risen += out[layer];
    }
    for (std::size_t layer = 0; layer < layers_.size(); ++layer) {
        out[layer] += (1 - risen) * flat[layer];
    }
    return out;
}

Texel SurfaceColor::mixedBy(const SurfacePoint& point, const Texels& colors, const Texels& details,
                            float& mask) const {
    const Weights weights = shares(point, details);
    Texel out{};
    for (std::size_t layer = 0; layer < layers_.size(); ++layer) {
        mask += weights[layer] * details[layer][3];
        for (std::size_t channel = 0; channel < out.size(); ++channel) {
            out[channel] += weights[layer] * colors[layer][channel];
        }
    }
    return out;
}

Texel SurfaceColor::stacked(const SurfacePoint& point, Texels& colors, const Texels& details,
                            float& mask) const {
    mask = details[0][3];
    if (layers_.size() < 2) {
        return colors[0];
    }
    const Texel seen = weight_.picture ? weightPicture_.at(point) : Texel{};
    float share =
        clamped(shareAt(weight_, seen, point.colors[1][0]) * weight_.strength + weight_.offset);
    share *= weight_.usesLayerAlpha ? colors[1][3] : 1;
    if (dropsClear_ && colors[0][3] < kClearLayer) {
        colors[1][3] *= share;
        share = 1;
    }
    mask = std::lerp(mask, details[1][3], share);
    return between(colors[0], colors[1], share);
}

Texel SurfaceColor::climbed(const SurfacePoint& point, const Texels& colors, const Texels& details,
                            float& mask) const {
    mask = details[0][3];
    if (layers_.size() < 2) {
        return colors[0];
    }
    const auto last = static_cast<float>(layers_.size() - 1);
    const float height = clamped(point.colors[1][0] * weight_.strength + weight_.offset) * last;
    const float step = std::fmin(std::floor(height), last - 1);
    const std::size_t upper = static_cast<std::size_t>(step) + 1;
    const LayerSource& over = layers_[upper];
    const LayerWeight weight = over.rule.weight.value_or(LayerWeight{});
    const Texel seen = weight.picture ? over.weight.at(point) : Texel{};
    float share = shareAt(weight, seen, clamped(height - step));
    share *= weight.usesLayerAlpha ? colors[upper][3] : 1;
    const float place = std::fmax(step + share - point.colors[1][1], 0.0F);
    const float low = std::fmin(std::floor(place), last - 1);
    const auto lower = static_cast<std::size_t>(low);
    mask = std::lerp(details[lower][3], details[lower + 1][3], place - low);
    return between(colors[lower], colors[lower + 1], place - low);
}

Texel SurfaceColor::tinted(std::size_t layer, const Texel& color, float mask,
                           const SurfacePoint& point, const Texel& tint) const {
    const SurfaceLayer& rule = layers_[layer].rule;
    const Texel& vertex = point.colors[0];
    const float shown = rule.invertsMask ? 1 - mask : mask;
    const float byVertex = clamped(shown * rule.vertexTint.amount);
    const float byPicture = rule.pictureTint.amount * (rule.tintFollowsMask ? mask : 1);
    const float byPalette = rule.paletteAmount * mask;
    Texel first = color;
    const float level = brightness(color);
    for (std::size_t channel = 0; channel < 3; ++channel) {
        first[channel] =
            std::lerp(color[channel],
                      tintedBy(rule.vertexTint, color[channel], level, vertex[channel]), byVertex);
    }
    Texel out = first;
    const float firstLevel = brightness(first);
    for (std::size_t channel = 0; channel < 3; ++channel) {
        const float painted = std::lerp(
            first[channel], tintedBy(rule.pictureTint, first[channel], firstLevel, tint[channel]),
            clamped(byPicture));
        out[channel] = tint_.now != nullptr && rule.pictureTint.amount > 0
                           ? std::lerp(painted, first[channel], vertex[3])
                           : first[channel];
        out[channel] *= std::lerp(1.0F, point.palettes[layer][channel], byPalette);
    }
    return out;
}

void SurfaceColor::recolor(Texel& color, float mask) const {
    const float share = ownShare_ * (1 - recolor_.masked * (1 - mask));
    const float scaled = brightness(color) * recolor_.scale;
    const float level = std::min(scaled, recolor_.brightest.value_or(scaled));
    for (std::size_t channel = 0; channel < own_.size(); ++channel) {
        color[channel] = std::lerp(color[channel], level * own_[channel], share);
    }
}

float SurfaceColor::covered(float picture, const SurfacePoint& point) const {
    const float corner = point.colors[0][3];
    if (fade_.steepness <= 0) {
        return picture * corner;
    }
    const float raised =
        fadeHeight_.now != nullptr ? fadeHeight_.at(point).at(fade_.height->channel) : picture;
    const float height = std::clamp(raised, kLowestCover, 1 - kLowestCover);
    const float over = height * corner;
    const float under = (1 - height) * (1 - corner);
    const float most = std::fmax(over, under);
    const float share = std::pow(over / most, fade_.steepness);
    const float out = share / (share + std::pow(under / most, fade_.steepness));
    return fade_.height && fade_.height->usesColorAlpha ? out * picture : out;
}

float SurfaceColor::leafCover(float alpha, float facing) const {
    if (cut_ <= 0 || !leafCut_.wholeWhenSmall) {
        return alpha;
    }
    if (isCover()) {
        return clamped(alpha * leafCut_.strength);
    }
    const float limit = std::fmin(
        leafCut_.lowest,
        leafCut_.edge + 1 - std::pow(std::fmin(std::fabs(facing), 1.0F), leafCut_.edgePower));
    return alpha >= limit ? 1 : 0;
}

float SurfaceColor::dirtCorner(const SurfacePoint& point) const {
    if (layers_.empty()) {
        return point.colors[1][3];
    }
    return dirt_.share == stagekit::DirtShare::FirstAlpha ? point.colors[0][3] : point.colors[1][1];
}

void SurfaceColor::soil(Texel& color, const SurfacePoint& point) const {
    if (dirtPicture_.now == nullptr) {
        return;
    }
    const Texel dirt = dirtPicture_.colorAt(point);
    const float laidOn = dirt[3] * dirtCorner(point);
    const float share =
        dirt_.strength * (dirt_.contrast ? clamped((laidOn - 1 + dirt_.level) * *dirt_.contrast)
                                         : laidOn * dirt_.level);
    const float gray = brightness(color);
    for (std::size_t channel = 0; channel < 3; ++channel) {
        const float laid = dirt_.way == stagekit::DirtWay::Mix
                               ? dirt[channel]
                               : overlaid(std::lerp(color[channel], gray, share), dirt[channel]);
        color[channel] = std::lerp(color[channel], laid, share);
    }
}

Texel SurfaceColor::layered(const SurfacePoint& point) const {
    Texels colors{};
    Texels details{};
    const Texel tint = tint_.colorAt(point);
    for (std::size_t layer = 0; layer < layers_.size(); ++layer) {
        details[layer] = layers_[layer].detail.at(point);
        colors[layer] =
            tinted(layer, layers_[layer].color.colorAt(point), details[layer][3], point, tint);
    }
    float mask = 0;
    Texel out = mix_ == LayerMix::Shares    ? mixedBy(point, colors, details, mask)
                : mix_ == LayerMix::Stacked ? stacked(point, colors, details, mask)
                                            : climbed(point, colors, details, mask);
    recolor(out, mask);
    if (fadesByCorner_) {
        out[3] = covered(out[3], point);
    }
    return out;
}

Texel SurfaceColor::plain(const SurfacePoint& point) const {
    Texel out = color_.at(point);
    const float mask = palette_ != nullptr ? mask_.at(point)[3] : 0;
    for (std::size_t channel = 0; channel < 3; ++channel) {
        out[channel] = linear(out[channel] * point.colors[0][channel]) *
                       std::lerp(1.0F, point.palettes[0][channel], mask);
    }
    if (cutsByEdge_ && !isCover()) {
        out[3] = out[3] >= cut_ ? 1 : 0;
    }
    out[3] = leafCover(covered(out[3], point), point.facing);
    recolor(out, surface_.at(point)[3]);
    return out;
}

float SurfaceColor::clearAt(const SurfacePoint& point) const {
    return isLeaf_ && surface_.now != nullptr ? surface_.at(point)[0] : 0;
}

Texel SurfaceColor::at(const SurfacePoint& point) const {
    Texel out = layers_.empty() ? plain(point) : layered(point);
    soil(out, point);
    if (fade_ != SurfaceFade{}) {
        out[3] = clamped(fade_.strength * std::pow(out[3], fade_.power));
    }
    return out;
}

}  // namespace stageforge
