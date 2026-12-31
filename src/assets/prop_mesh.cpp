#include "assets/prop_mesh.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <limits>
#include <map>
#include <optional>
#include <ranges>
#include <span>
#include <utility>
#include <vector>

#include "assets/corner_pack.hpp"
#include "assets/cut_levels.hpp"
#include "assets/layer_pictures.hpp"
#include "assets/picture_edges.hpp"
#include "assets/picture_key.hpp"
#include "assets/picture_span.hpp"
#include "scene/place.hpp"
#include "stagekit/formats/plain_material.hpp"

namespace stageforge {
namespace {

using stagekit::Finish;
using stagekit::Vec3;

constexpr int kLargestPicture = 512;
constexpr int kLargestDetail = 256;
constexpr int kExact = 0;
constexpr float kUsualCut = 0.5F;
constexpr float kFlat = 1e-4F;
constexpr float kLeastRepeat = 1e-3F;
constexpr std::size_t kLastChannel = 3;
constexpr std::uint8_t kPlainDirtSet = 1;
constexpr std::array<std::size_t, 3> kClockwise{0, 2, 1};
constexpr stagekit::Color kWhite{255, 255, 255, 255};
constexpr stagekit::Color kNone{0, 0, 0, 0};

stagekit::Image fitted(const stagekit::Image& image, int most) {
    const int largest = std::max(image.width, image.height);
    if (largest <= most) {
        return image;
    }
    const auto fit = [&](int size) { return std::max(1, size * most / largest); };
    return image.scaled(fit(image.width), fit(image.height));
}

stagekit::Color tinted(const stagekit::Color& color, const std::array<float, 4>& tint) {
    stagekit::Color out;
    for (std::size_t channel = 0; channel < out.size(); ++channel) {
        const float value = static_cast<float>(color[channel]) * tint[channel];
        out[channel] = static_cast<std::uint8_t>(std::clamp(value, 0.0F, 255.0F));
    }
    return out;
}

Vec3 faceNormal(const std::array<Vec3, 3>& corners) {
    return stagekit::normalized(stagekit::cross(corners[1] - corners[0], corners[2] - corners[0]));
}

Layer layerOf(const stagekit::AssetMaterial& material) {
    switch (material.finish) {
        case Finish::Decal: return Layer::Decal;
        case Finish::Glass: return Layer::Glass;
        default: break;
    }
    return material.alpha == stagekit::AlphaMode::Blend ? Layer::Blended : Layer::Solid;
}

bool isStrand(const stagekit::AssetMesh& mesh, const stagekit::AssetMaterial& material) {
    if (material.finish != Finish::Cable || !mesh.hasNormals || mesh.uvSets == 0) {
        return false;
    }
    float area = 0;
    float around = 0;
    for (std::size_t first = 0; first + 2 < mesh.triangles.size(); first += 3) {
        const Vec3& a = mesh.vertices.at(mesh.triangles[first]).position;
        const Vec3 b = mesh.vertices.at(mesh.triangles[first + 1]).position - a;
        const Vec3 c = mesh.vertices.at(mesh.triangles[first + 2]).position - a;
        area += stagekit::length(stagekit::cross(b, c));
        around += stagekit::dot(b, b) + stagekit::dot(c, c);
    }
    return area <= around * kFlat;
}

struct Look {
    std::size_t step = 0;
    Layer layer = Layer::Solid;
    bool isStrand = false;
    stagekit::AlphaMode alpha = stagekit::AlphaMode::Opaque;
    Finish finish = Finish::Plain;
    bool bothSides = false;
    std::optional<std::size_t> picture;
    std::array<float, 3> glow{};
    std::optional<std::size_t> glowPicture;
    std::optional<std::size_t> normalPicture;
    std::optional<std::size_t> surfacePicture;
    float rough = 1;
    float metal = 0;
    std::optional<std::size_t> palette;
    std::size_t paletteChannel = 0;
    std::optional<std::size_t> mask;
    std::optional<std::size_t> layered;
    std::optional<std::size_t> dirty;
    std::optional<std::size_t> heightFaded;
    bool fadesByCorner = false;
    float fadeStrength = 1;
    float fadePower = 1;
    float steepness = 0;
    float recolorAmount = 0;
    float recolorScale = 1;
    float recolorMasked = 0;
    std::optional<float> recolorBrightest;
    std::array<float, 4> leafCut{};
    bool leafWholeWhenSmall = false;
    auto operator<=>(const Look&) const = default;
};

bool risesByPicture(const stagekit::AssetMaterial& material) {
    return material.fade.height && material.fade.steepness > 0 && !material.layers;
}

bool movesIndex(const stagekit::AssetMaterial& material) {
    return material.dirt && !material.layers && material.palette &&
           material.palette->channel >= kLastChannel;
}

bool movesDirtUv(const stagekit::AssetMaterial& material) {
    return material.dirt && !material.layers && material.dirt->picture.uv.set > kPlainDirtSet;
}

std::uint8_t swappedSet(std::uint8_t set, std::uint8_t dirtSet) {
    if (set == kPlainDirtSet) {
        return dirtSet;
    }
    return set == dirtSet ? kPlainDirtSet : set;
}

bool hasColumn(const stagekit::AssetMesh& mesh, const stagekit::AssetMaterial& material) {
    if (mesh.hasColors[0] || !material.layers) {
        return mesh.hasColors[0];
    }
    return std::ranges::any_of(material.layers->layers, [&](const SurfaceLayer& layer) {
        return layer.paletteColumn && mesh.hasColors.at(layer.paletteColumn->set);
    });
}

Look lookOf(const stagekit::AssetMesh& mesh, const stagekit::AssetMaterial& material,
            std::size_t step) {
    const stagekit::LeafCut leafCut = material.leafCut.value_or(stagekit::LeafCut{});
    Look out{.step = step,
             .layer = layerOf(material),
             .isStrand = isStrand(mesh, material),
             .alpha = material.alpha,
             .finish = material.finish,
             .bothSides = material.bothSides || material.finish == Finish::Leaf,
             .picture = material.colorPicture,
             .glow = material.glow,
             .glowPicture = material.glowPicture,
             .normalPicture = material.normalPicture,
             .surfacePicture = material.surfacePicture,
             .fadeStrength = material.fade.strength,
             .fadePower = material.fade.power,
             .steepness = material.fade.steepness,
             .recolorAmount = material.recolor.amount,
             .recolorScale = material.recolor.scale,
             .recolorMasked = material.recolor.masked,
             .recolorBrightest = material.recolor.brightest,
             .leafCut = {leafCut.lowest, leafCut.strength, leafCut.edge, leafCut.edgePower},
             .leafWholeWhenSmall = leafCut.wholeWhenSmall};
    if (material.surfacePicture) {
        out.rough = material.rough;
        out.metal = material.metal;
    }
    if (material.layers) {
        out.layered = mesh.material;
        out.fadesByCorner = material.fadesByVertex;
    }
    if (material.palette && hasColumn(mesh, material)) {
        out.palette = material.palette->picture;
        out.paletteChannel = std::min(material.palette->channel, kLastChannel);
        out.mask = material.palette->mask;
    }
    if (material.dirt) {
        out.dirty = mesh.material;
        if (movesIndex(material)) {
            out.paletteChannel = 0;
        }
    }
    if (risesByPicture(material)) {
        out.heightFaded = mesh.material;
    }
    return out;
}

std::array<stagekit::Color, 2> plainColorsOf(const stagekit::Vertex& corner,
                                             const stagekit::AssetMesh& mesh,
                                             const stagekit::AssetMaterial& material) {
    if (!mesh.hasColors[0]) {
        return {tinted(kWhite, material.color), kWhite};
    }
    const stagekit::Color& given = corner.colors[0];
    stagekit::Color shown = material.palette ? kWhite : given;
    shown[3] = material.fadesByVertex ? given[3] : kWhite[3];
    return {tinted(shown, material.color), material.palette ? given : kWhite};
}

std::array<stagekit::Color, 2> colorsOf(const stagekit::Vertex& corner,
                                        const stagekit::AssetMesh& mesh,
                                        const stagekit::AssetMaterial& material) {
    const std::array<stagekit::Color, 2> given{mesh.hasColors[0] ? corner.colors[0] : kWhite,
                                               mesh.hasColors[1] ? corner.colors[1] : kNone};
    if (material.layers) {
        return given;
    }
    std::array<stagekit::Color, 2> out = plainColorsOf(corner, mesh, material);
    if (material.dirt) {
        if (movesIndex(material)) {
            out[1][0] = out[1][kLastChannel];
        }
        const bool isFirst = material.dirt->share == stagekit::DirtShare::FirstAlpha;
        out[1][kLastChannel] = isFirst ? given[0][3] : given[1][1];
    }
    return out;
}

Corners cornersOf(const stagekit::AssetMaterial& material) {
    return material.layers || material.dirt || risesByPicture(material) ? Corners::Full
                                                                        : Corners::Slim;
}

struct Step {
    int level = 0;
    float farthest = std::numeric_limits<float>::infinity();
};

std::vector<Step> stepsOf(const stagekit::ModelAsset& model, Steps steps, std::size_t firstStep) {
    std::map<int, std::optional<float>> levels;
    for (const stagekit::AssetPart& part : model.parts) {
        if (part.drawn) {
            std::optional<float>& distance = levels[part.level];
            distance = std::max(distance, part.distance);
        }
    }
    std::vector<Step> out;
    for (const auto& [level, distance] : levels) {
        out.push_back({.level = level});
        if (steps == Steps::Finest || !distance) {
            break;
        }
        out.back().farthest = *distance * kUnitsPerMeter;
    }
    if (firstStep > 0 && out.size() > 1) {
        const std::size_t skipped = std::min(firstStep, out.size() - 1);
        out.erase(out.begin(), out.begin() + static_cast<std::ptrdiff_t>(skipped));
    }
    return out;
}

class PropMesh {
public:
    PropMesh(const stagekit::ModelAsset& model, ActorData& out)
        : model_(model), mesh_(out.bodies.emplace_back().mesh), bounds_(out.bounds) {
        mesh_.isForPlaces = true;
    }

    void add(const stagekit::AssetPart& part, std::size_t step, Corners corners) {
        for (const stagekit::AssetMesh& mesh : part.meshes) {
            if (cornersOf(model_.materials.at(mesh.material)) == corners) {
                add(mesh, part, step);
            }
        }
    }
    void endSlim() { mesh_.slimCount = mesh_.vertices.size(); }
    void finish() {
        for (auto& [batch, triangles] : std::views::values(looks_)) {
            batch.finish.middle = middleOf(triangles);
            batch.first = mesh_.triangles.size();
            batch.count = triangles.size();
            mesh_.triangles.insert(mesh_.triangles.end(), triangles.begin(), triangles.end());
            mesh_.batches.push_back(std::move(batch));
        }
    }
    [[nodiscard]] std::shared_ptr<const SolidShape> shape() const {
        return std::make_shared<const SolidShape>(bounds_, solidPoints_, solidCorners_);
    }

private:
    struct Drawn {
        Batch batch;
        std::vector<std::uint32_t> triangles;
    };

    Drawn& drawn(const Look& look, const std::string& name) {
        const auto [found, isNew] = looks_.try_emplace(look);
        if (isNew) {
            found->second.batch = addMaterial(look, name);
        }
        return found->second;
    }

    Batch addMaterial(const Look& look, const std::string& name) {
        const bool isBlended = look.layer != Layer::Solid;
        const bool isCut =
            look.alpha == stagekit::AlphaMode::Mask && (!isBlended || look.layer == Layer::Decal);
        const stagekit::Material plain = stagekit::plainMaterial(
            name, {.alphaMode = isBlended ? stagekit::AlphaMode::Blend : look.alpha,
                   .lighting = stagekit::Lighting::World,
                   .doubleSided = look.bothSides || look.isStrand});
        mesh_.vertexMaterials.push_back(vertexMaterial(plain));
        mesh_.pixelMaterials.push_back(pixelMaterial(plain));
        mesh_.materials.push_back(name);
        Batch batch{.material = mesh_.materials.size() - 1,
                    .state = renderState(plain),
                    .translucent = stagekit::isTranslucent(plain),
                    .glow = look.glow,
                    .cut = isCut ? kUsualCut : 0,
                    .leafCut = {look.leafCut[0], look.leafCut[1], look.leafCut[2], look.leafCut[3],
                                look.leafWholeWhenSmall},
                    .finish = {.layer = look.layer,
                               .kind = look.finish,
                               .isStrand = look.isStrand,
                               .rough = look.rough,
                               .metal = look.metal,
                               .paletteChannel = static_cast<std::uint8_t>(look.paletteChannel),
                               .fadesByCorner = look.fadesByCorner},
                    .step = look.step,
                    .fade = {.strength = look.fadeStrength,
                             .power = look.fadePower,
                             .steepness = look.steepness,
                             .height = {},
                             .finish = {},
                             .normal = {}},
                    .recolor = {look.recolorAmount, look.recolorScale, look.recolorMasked,
                                look.recolorBrightest}};
        if (look.layered) {
            batch.layers = layersOf(model_.materials.at(*look.layered));
        }
        if (look.dirty) {
            batch.dirt = dirtOf(model_.materials.at(*look.dirty));
        }
        if (look.heightFaded) {
            batch.fade.height = fadeHeightOf(model_.materials.at(*look.heightFaded));
        }
        batch.textures[slot::kPalette].image = picture(look.palette, kExact);
        if (batch.layers) {
            return batch;
        }
        batch.textures[slot::kColor].image = isCut && !isBlended && look.finish != Finish::Leaf
                                                 ? cutPicture(look.picture, batch.cut)
                                                 : picture(look.picture, kLargestPicture);
        batch.textures[slot::kGlow].image = picture(look.glowPicture, kLargestPicture);
        batch.textures[slot::kNormal].image = picture(look.normalPicture, kLargestDetail);
        batch.textures[slot::kSurface].image = picture(look.surfacePicture, kLargestDetail);
        batch.textures[slot::kMask].image = picture(look.mask, kLargestDetail);
        return batch;
    }

    SurfaceLayers layersOf(const stagekit::AssetMaterial& material) {
        requireSound(*material.layers);
        SurfaceLayers out = *material.layers;
        for (const LayerPicture& one : picturesOf(out)) {
            *one.picture = picture(*one.picture, one.isColor ? kLargestPicture : kLargestDetail);
        }
        return out;
    }

    stagekit::SurfaceDirt dirtOf(const stagekit::AssetMaterial& material) {
        stagekit::SurfaceDirt out = *material.dirt;
        LayerUv& uv = out.picture.uv;
        requireDrawn(uv);
        out.picture.picture = picture(out.picture.picture, kLargestPicture);
        if (movesDirtUv(material)) {
            uv.set = kPlainDirtSet;
        }
        return out;
    }

    stagekit::FadeHeight fadeHeightOf(const stagekit::AssetMaterial& material) {
        stagekit::FadeHeight out = *material.fade.height;
        LayerUv& uv = out.picture.uv;
        requireDrawn(uv);
        out.picture.picture = picture(out.picture.picture, kLargestDetail);
        if (movesDirtUv(material)) {
            uv.set = swappedSet(uv.set, material.dirt->picture.uv.set);
        }
        return out;
    }

    std::optional<std::size_t> picture(std::optional<std::size_t> index, int most) {
        return index ? std::optional(picture(*index, most)) : std::nullopt;
    }

    std::size_t picture(std::size_t index, int most) {
        const auto [found, isNew] = pictures_.emplace(std::pair(index, most), mesh_.images.size());
        if (isNew) {
            addPicture(index, most);
        }
        return found->second;
    }

    std::optional<std::size_t> cutPicture(std::optional<std::size_t> index, float cut) {
        if (!index) {
            return std::nullopt;
        }
        const auto [found, isNew] = cutPictures_.emplace(*index, mesh_.images.size());
        if (isNew) {
            addPicture(*index, kLargestPicture);
            if (!isStreamed(mesh_, found->second)) {
                mesh_.cutImages.emplace(found->second, cutLevels(mesh_.images[found->second], cut));
            }
        }
        return found->second;
    }

    void addPicture(std::size_t index, int most) {
        const auto& [name, image, key] = model_.pictures.at(index);
        if (most == kExact) {
            mesh_.exactImages.insert(mesh_.images.size());
        }
        mesh_.sources.push_back({.key = image.pixels.empty() ? key : std::string()});
        mesh_.images.push_back(most == kExact ? image : fitted(image, most));
        mesh_.imageContents.push_back(contentOf(mesh_.images.back()));
    }

    void measure(const stagekit::AssetMesh& mesh, const stagekit::Matrix& place, Batch& batch) {
        const stagekit::AssetMaterial& material = model_.materials.at(mesh.material);
        std::array<std::optional<float>, kDrawnUvSets> spans;
        const auto raise = [&](std::size_t image, const LayerUv& uv) {
            if (!isStreamed(mesh_, image)) {
                return;
            }
            if (!spans[uv.set]) {
                spans[uv.set] = spanOf(mesh, place, uv.set);
            }
            const float repeat = std::fmin(std::fabs(uv.repeat.u), std::fabs(uv.repeat.v));
            float& span = mesh_.sources[image].span;
            span = std::fmax(span, *spans[uv.set] / std::fmax(repeat, kLeastRepeat));
        };
        for (const TextureRef& texture : batch.textures) {
            if (texture.image) {
                raise(*texture.image, {});
            }
        }
        if (batch.dirt) {
            raise(batch.dirt->picture.picture, material.dirt->picture.uv);
        }
        if (batch.fade.height) {
            raise(batch.fade.height->picture.picture, material.fade.height->picture.uv);
        }
        if (batch.layers) {
            for (const LayerPicture& one : picturesOf(*batch.layers)) {
                raise(*one.picture, one.uv);
            }
        }
    }

    [[nodiscard]] Vec3 middleOf(const std::vector<std::uint32_t>& triangles) const {
        stagekit::Bounds around;
        for (const std::uint32_t corner : triangles) {
            const auto& [x, y, z] = mesh_.vertices[corner].position;
            around.add({x, y, z});
        }
        return around.empty() ? Vec3{} : around.center();
    }

    void add(const stagekit::AssetMesh& mesh, const stagekit::AssetPart& part, std::size_t step) {
        const stagekit::AssetMaterial& material = model_.materials.at(mesh.material);
        const Look look = lookOf(mesh, material, step);
        auto& [batch, triangles] = drawn(look, material.name);
        measure(mesh, part.place, batch);
        if (step == 0) {
            addSolid(mesh, part.place);
        }
        const auto vertex = [&](std::size_t from, const Vec3& normal) {
            const stagekit::Vertex& corner = mesh.vertices.at(from);
            addVertex(corner, part.place, normal, colorsOf(corner, mesh, material));
            if (movesDirtUv(material)) {
                std::array<stagekit::Vec2, kDrawnUvSets>& uvs = mesh_.vertices.back().uvs;
                std::swap(uvs[kPlainDirtSet], uvs[material.dirt->picture.uv.set]);
            }
        };
        const std::size_t shared = mesh_.vertices.size();
        for (std::size_t from = 0; mesh.hasNormals && from < mesh.vertices.size(); ++from) {
            vertex(from, part.place.normal(mesh.vertices[from].normal));
        }
        for (std::size_t first = 0; first + 2 < mesh.triangles.size(); first += 3) {
            const auto cornerAt = [&](std::size_t corner) {
                const Vec3& at = mesh.vertices.at(mesh.triangles[first + corner]).position;
                return part.place.point(at) * kUnitsPerMeter;
            };
            for (const std::size_t corner : kClockwise) {
                const std::size_t from = mesh.triangles[first + corner];
                if (!mesh.hasNormals) {
                    vertex(from, faceNormal({cornerAt(0), cornerAt(1), cornerAt(2)}));
                }
                triangles.push_back(static_cast<std::uint32_t>(
                    mesh.hasNormals ? shared + from : mesh_.vertices.size() - 1));
            }
        }
    }

    void addSolid(const stagekit::AssetMesh& mesh, const stagekit::Matrix& place) {
        const auto first = static_cast<std::uint32_t>(solidPoints_.size());
        for (const stagekit::Vertex& vertex : mesh.vertices) {
            solidPoints_.push_back(place.point(vertex.position) * kUnitsPerMeter);
        }
        const std::size_t whole = mesh.triangles.size() / 3 * 3;
        for (const std::uint32_t corner : std::span(mesh.triangles).first(whole)) {
            bounds_.add(solidPoints_.at(first + corner));
            solidCorners_.push_back(first + corner);
        }
    }

    void addVertex(const stagekit::Vertex& from, const stagekit::Matrix& place, const Vec3& normal,
                   const std::array<stagekit::Color, 2>& colors) {
        const Vec3 at = place.point(from.position) * kUnitsPerMeter;
        mesh_.vertices.push_back({.position = {at.x, at.y, at.z},
                                  .normal = packNormal(stagekit::normalized(normal)),
                                  .uvs = {from.uvs[0], from.uvs[1], from.uvs[2], from.uvs[3]},
                                  .colors = colors});
    }

    const stagekit::ModelAsset& model_;
    MeshData& mesh_;
    stagekit::Bounds& bounds_;
    std::map<Look, Drawn> looks_;
    std::map<std::pair<std::size_t, int>, std::size_t> pictures_;
    std::map<std::size_t, std::size_t> cutPictures_;
    std::vector<Vec3> solidPoints_;
    std::vector<std::uint32_t> solidCorners_;
};

}  // namespace

ActorData propData(std::string key, const stagekit::ModelAsset& model, Steps steps,
                   std::size_t firstStep) {
    ActorData out{.key = std::move(key), .firstStep = firstStep};
    PropMesh mesh(model, out);
    const std::vector<Step> drawn = stepsOf(model, steps, firstStep);
    const auto addAll = [&](Corners corners) {
        for (std::size_t step = 0; step < drawn.size(); ++step) {
            for (const stagekit::AssetPart& part : model.parts) {
                if (part.drawn && part.level == drawn[step].level) {
                    mesh.add(part, step, corners);
                }
            }
        }
    };
    addAll(Corners::Slim);
    mesh.endSlim();
    addAll(Corners::Full);
    mesh.finish();
    std::ranges::transform(drawn, std::back_inserter(out.bodies.front().mesh.steps),
                           &Step::farthest);
    holdEdges(out.bodies.front().mesh);
    out.shape = mesh.shape();
    return out;
}

}  // namespace stageforge
