#include "assets/sketch.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <ranges>
#include <tuple>

#include "assets/picture_edges.hpp"
#include "assets/picture_key.hpp"
#include "assets/picture_uses.hpp"

namespace stageforge {
namespace {

using stagekit::Bounds;
using stagekit::Color;
using stagekit::Image;
using stagekit::Matrix;
using stagekit::Tone;
using stagekit::Vec3;

constexpr int kBlock = 8;
constexpr std::size_t kWithLevels = 4;
constexpr std::size_t kWithoutLevels = 3;
constexpr float kNothing = -std::numeric_limits<float>::infinity();
constexpr float kKept = std::numeric_limits<float>::infinity();
constexpr float kYaw = 35;
constexpr float kPitch = 24;
constexpr float kFill = 0.9F;
constexpr float kHalf = 0.5F;
constexpr float kLeastFilm = 2.0F / 255;
constexpr float kFullCover = 254.0F / 255;
constexpr float kGamma = 2.2F;
constexpr float kDecalLift = 1;
constexpr int kBandRows = 16;
constexpr float kLeastArea = 1e-6F;
constexpr std::size_t kFewFilms = std::size_t{1} << 14U;

float edge(const Vec3& a, const Vec3& b, float x, float y) {
    return (b.x - a.x) * (y - a.y) - (b.y - a.y) * (x - a.x);
}

class Side {
public:
    Side(const Vec3& from, const Vec3& to, float area)
        : isTurned_(std::tie(to.x, to.y) < std::tie(from.x, from.y)),
          low_(isTurned_ ? to : from),
          high_(isTurned_ ? from : to),
          isFlipped_(isTurned_ != (area < 0)),
          ownsLine_(!isFlipped_) {}

    [[nodiscard]] float inside(float x, float y) const {
        const float gap = edge(low_, high_, x, y);
        return isFlipped_ ? -gap : gap;
    }
    [[nodiscard]] bool holds(float inside) const {
        return inside > 0 || (inside == 0 && ownsLine_);
    }

private:
    bool isTurned_ = false;
    Vec3 low_;
    Vec3 high_;
    bool isFlipped_ = false;
    bool ownsLine_ = false;
};

Vec3 normalOf(const MeshVertex& vertex) {
    const auto& [x, y, z, w] = vertex.normal;
    return {static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)};
}

std::array<Vec3, 8> cornersOf(const Bounds& box) {
    std::array<Vec3, 8> out;
    for (unsigned corner = 0; corner < out.size(); ++corner) {
        out[corner] = {(corner & 1U) != 0 ? box.high.x : box.low.x,
                       (corner & 2U) != 0 ? box.high.y : box.low.y,
                       (corner & 4U) != 0 ? box.high.z : box.low.z};
    }
    return out;
}

using Vec2Set = std::array<stagekit::Vec2, 4>;

struct Seen {
    Tone color{};
    float cover = 0;
};

Seen blended(const Seen& below, const Tone& above, float over) {
    const float under = below.cover * (1 - over);
    const float total = over + under;
    if (total <= 0) {
        return {};
    }
    Seen out{.cover = total};
    for (std::size_t channel = 0; channel < out.color.size(); ++channel) {
        out.color[channel] = (above[channel] * over + below.color[channel] * under) / total;
    }
    return out;
}

bool isBareWater(const Batch& batch) {
    return batch.finish.kind == stagekit::Finish::Water && !batch.layers &&
           !batch.textures[slot::kColor].image;
}

void dropUnused(MeshData& mesh, const PictureLevels& levels) {
    for (Image& image : mesh.images) {
        if (!levels.has(image)) {
            image = {};
        }
    }
    mesh.cutImages.clear();
}

std::array<float, 4> uvAreas(const std::array<Vec2Set, 3>& uvs, float pixels) {
    std::array<float, 4> out{};
    for (std::size_t set = 0; set < out.size(); ++set) {
        const auto& [p, q, r] = std::array{uvs[0][set], uvs[1][set], uvs[2][set]};
        out[set] = std::fabs((q.u - p.u) * (r.v - p.v) - (q.v - p.v) * (r.u - p.u)) / pixels;
    }
    return out;
}

bool touches(const std::array<Vec3, 3>& corners, const Image& picture) {
    const auto crosses = [](float a, float b, float c, int size) {
        const auto [least, most] = std::minmax({a, b, c});
        const float first = std::fmax(std::ceil(least - kHalf), 0.0F);
        return first <= std::fmin(std::floor(most - kHalf), static_cast<float>(size - 1));
    };
    const auto& [p, q, r] = corners;
    return crosses(p.x, q.x, r.x, picture.width) && crosses(p.y, q.y, r.y, picture.height);
}

template <std::size_t Count>
std::array<float, Count> mixed(const std::array<float, Count>& a, const std::array<float, Count>& b,
                               const std::array<float, Count>& c, const Vec3& shares) {
    std::array<float, Count> out{};
    for (std::size_t at = 0; at < Count; ++at) {
        out[at] = shares.x * a[at] + shares.y * b[at] + shares.z * c[at];
    }
    return out;
}

SurfacePoint mixed(const SurfacePoint& a, const SurfacePoint& b, const SurfacePoint& c,
                   const Vec3& shares) {
    SurfacePoint out;
    for (std::size_t set = 0; set < out.uvs.size(); ++set) {
        const auto& [p, q, r] = std::array{a.uvs[set], b.uvs[set], c.uvs[set]};
        out.uvs[set] = {shares.x * p.u + shares.y * q.u + shares.z * r.u,
                        shares.x * p.v + shares.y * q.v + shares.z * r.v};
    }
    for (std::size_t set = 0; set < out.colors.size(); ++set) {
        out.colors[set] = mixed(a.colors[set], b.colors[set], c.colors[set], shares);
    }
    for (std::size_t layer = 0; layer < out.palettes.size(); ++layer) {
        out.palettes[layer] =
            mixed(a.palettes[layer], b.palettes[layer], c.palettes[layer], shares);
    }
    out.facing = shares.x * a.facing + shares.y * b.facing + shares.z * c.facing;
    return out;
}

}  // namespace

Color shownAs(const Tone& seen, const DayLight& day) {
    const Tone shown = shownColor(seen, day);
    Color out{0, 0, 0, 255};
    for (std::size_t channel = 0; channel < shown.size(); ++channel) {
        out[channel] = static_cast<std::uint8_t>(std::lround(shown[channel] * 255));
    }
    return out;
}

Matrix viewFromAbove(const Bounds& shown, SketchSize size) {
    const float scale = static_cast<float>(size.width) / shown.size().x;
    return Matrix({scale, 0, 0}, {0, 0, scale}, {0, scale, 0},
                  {-shown.low.x * scale, -shown.low.z * scale, 0});
}

Matrix viewFromFront(const Bounds& shown, SketchSize size) {
    const Matrix turned = stagekit::Placement{{}, {-kPitch, kYaw, 0}}.matrix().inverse();
    Bounds flat;
    for (const Vec3& corner : cornersOf(shown)) {
        flat.add(turned.point(corner));
    }
    const Vec3 around = flat.size();
    const float scale =
        kFill * std::min(static_cast<float>(size.width) / std::max(around.x, 1.0F),
                         static_cast<float>(size.height) / std::max(around.y, 1.0F));
    const Vec3 middle = flat.center();
    const Matrix toPicture({scale, 0, 0}, {0, -scale, 0}, {0, 0, scale},
                           {static_cast<float>(size.width) * kHalf - middle.x * scale,
                            static_cast<float>(size.height) * kHalf + middle.y * scale, 0});
    return toPicture * turned;
}

SketchModel::SketchModel(ActorData model) : bounds_(model.bounds) {
    for (ActorBody& body : model.bodies) {
        meshes_.push_back(std::move(body.mesh));
    }
    for (MeshData& mesh : meshes_) {
        holdEdges(mesh);
        levels_.add(mesh);
        dropUnused(mesh, levels_);
        addKeyed(mesh);
    }
}

void SketchModel::addKeyed(const MeshData& mesh) {
    for (const Batch& batch : mesh.batches) {
        Reader reader{&mesh, &batch, {}};
        for (const PictureUse& use : usesOf(batch)) {
            if (!isStreamed(mesh, use.picture)) {
                continue;
            }
            const Image* const image = &mesh.images[use.picture];
            auto found = std::ranges::find_if(keyed_, [&](const KeyedPicture& one) {
                return one.image == image && one.cut == use.cut;
            });
            if (found == keyed_.end()) {
                found = keyed_.insert(found, {image, mesh.sources[use.picture].key, use.cut});
            }
            found->isWhole = found->isWhole || use.isWhole;
            reader.uses.push_back({static_cast<std::size_t>(found - keyed_.begin()), use.uv});
        }
        if (!reader.uses.empty()) {
            readers_.push_back(std::move(reader));
        }
    }
}

std::size_t SketchModel::bytes() const {
    std::size_t total = sizeof(SketchModel) + meshes_.capacity() * sizeof(MeshData);
    for (const MeshData& mesh : meshes_) {
        total += mesh.vertices.capacity() * sizeof(MeshVertex) +
                 mesh.triangles.capacity() * sizeof(std::uint32_t) +
                 mesh.batches.capacity() * sizeof(Batch);
        for (const Image& image : mesh.images) {
            total += sizeof(Image) +
                     image.pixels.capacity() * sizeof(Color) * kWithLevels / kWithoutLevels;
        }
    }
    return total;
}

Sketch::Sketch(SketchSize size, const Matrix& toPicture)
    : toPicture_(Matrix({kSamples, 0, 0}, {0, kSamples, 0}, {0, 0, kSamples}, {}) * toPicture),
      picture_(size.width * kSamples, size.height * kSamples, {0, 0, 0, 0}),
      solid_(picture_.pixels.size()),
      nearest_(picture_.pixels.size(), kNothing),
      ranks_(picture_.pixels.size()),
      bands_(static_cast<std::size_t>((picture_.height + kBandRows - 1) / kBandRows),
             {.films = {}, .most = kFewFilms}),
      blocksAcross_((picture_.width + kBlock - 1) / kBlock),
      blocksDown_((picture_.height + kBlock - 1) / kBlock) {}

void Sketch::measure(const SketchModel& model, const Matrix& place,
                     std::span<PictureDemand> demands) const {
    const Matrix onPicture = toPicture_ * place;
    for (const auto& [mesh, batch, uses] : model.readers_) {
        for (std::size_t at = batch->first; at + 2 < batch->first + batch->count; at += 3) {
            std::array<Vec3, 3> corners;
            std::array<Vec2Set, 3> uvs;
            for (std::size_t corner = 0; corner < corners.size(); ++corner) {
                const MeshVertex& vertex = mesh->vertices[mesh->triangles[at + corner]];
                const auto& [x, y, z] = vertex.position;
                corners[corner] = onPicture.point({x, y, z});
                uvs[corner] = vertex.uvs;
            }
            const float area = std::fabs(edge(corners[0], corners[1], corners[2].x, corners[2].y));
            if (!(area > kLeastArea) || !touches(corners, picture_)) {
                continue;
            }
            const std::array<float, 4> areas = uvAreas(uvs, area);
            for (const auto& [keyed, uv] : uses) {
                demands[keyed].add(areas[uv.set] * std::fabs(uv.repeat.u * uv.repeat.v), area);
            }
        }
    }
}

void Sketch::draw(const SketchModel& model, const PictureLevels& pictures, const Matrix& place,
                  const Texel& ownLook, std::uint32_t rank) {
    const Matrix onPicture = toPicture_ * place;
    for (const MeshData& mesh : model.meshes_) {
        for (const Batch& batch : mesh.batches) {
            SurfaceColor surface(mesh, batch, ownLook, pictures);
            const bool isWater = water_ && water_->colorsModels() && isBareWater(batch);
            const Paint paint{batch.cut,
                              isWater || (batch.translucent && batch.finish.layer == Layer::Solid)
                                  ? Layer::Blended
                                  : batch.finish.layer,
                              rank, isWater};
            const auto normalAt = [&](std::size_t at) {
                return stagekit::normalized(
                    place.normal(normalOf(mesh.vertices[mesh.triangles[at]])));
            };
            const auto cornerOf = [&](std::size_t at) {
                const MeshVertex& vertex = mesh.vertices[mesh.triangles[at]];
                const auto& [x, y, z] = vertex.position;
                return Corner{onPicture.point({x, y, z}), surface.corner(vertex), {}};
            };
            for (std::size_t at = batch.first; at + 2 < batch.first + batch.count; at += 3) {
                std::array corners{cornerOf(at), cornerOf(at + 1), cornerOf(at + 2)};
                const bool isFront =
                    edge(corners[0].at, corners[1].at, corners[2].at.x, corners[2].at.y) > 0;
                for (std::size_t corner = 0; corner < corners.size(); ++corner) {
                    const Vec3 normal = normalAt(at + corner);
                    corners[corner].surface.facing = normal.y;
                    corners[corner].light =
                        sideLight(isFront || normal.y >= 0 ? normal : normal * -1, day_);
                }
                fill(corners, surface, paint);
            }
        }
    }
}

void Sketch::keep() {
    settle(false);
    std::vector<bool> isUsed(static_cast<std::size_t>(blocksAcross_) *
                             static_cast<std::size_t>(blocksDown_));
    for (int y = 0; y < picture_.height; ++y) {
        for (int x = 0; x < picture_.width; ++x) {
            if (nearest_[static_cast<std::size_t>(y * picture_.width + x)] == kKept) {
                isUsed[static_cast<std::size_t>(y / kBlock * blocksAcross_ + x / kBlock)] = true;
            }
        }
    }
    const auto wide = static_cast<std::size_t>(blocksAcross_) + 1;
    emptyBlocks_.assign(wide * (static_cast<std::size_t>(blocksDown_) + 1), 0);
    for (std::size_t y = 1; y <= static_cast<std::size_t>(blocksDown_); ++y) {
        for (std::size_t x = 1; x < wide; ++x) {
            const bool used = isUsed[(y - 1) * (wide - 1) + x - 1];
            emptyBlocks_[y * wide + x] = emptyBlocks_[(y - 1) * wide + x] +
                                         emptyBlocks_[y * wide + x - 1] -
                                         emptyBlocks_[(y - 1) * wide + x - 1] + (used ? 0 : 1);
        }
    }
}

Sketch::Blocks Sketch::blocksOf(const Bounds& scene) const {
    Bounds flat;
    for (const Vec3& corner : cornersOf(scene)) {
        flat.add(toPicture_.point(corner));
    }
    const auto within = [](float at, int most) {
        return static_cast<std::size_t>(
            std::clamp(at / static_cast<float>(kBlock), 0.0F, static_cast<float>(most)));
    };
    return {.left = within(std::floor(flat.low.x), blocksAcross_),
            .right = within(std::ceil(flat.high.x) + kBlock - 1, blocksAcross_),
            .top = within(std::floor(flat.low.y), blocksDown_),
            .bottom = within(std::ceil(flat.high.y) + kBlock - 1, blocksDown_),
            .nearest = flat.high.z};
}

float Sketch::roomIn(const Bounds& scene) const {
    const Blocks blocks = blocksOf(scene);
    if (blocks.empty()) {
        return 0;
    }
    if (emptyBlocks_.empty()) {
        return 1;
    }
    const auto& [left, right, top, bottom, nearest] = blocks;
    const auto wide = static_cast<std::size_t>(blocksAcross_) + 1;
    const std::uint32_t empty = emptyBlocks_[bottom * wide + right] +
                                emptyBlocks_[top * wide + left] - emptyBlocks_[top * wide + right] -
                                emptyBlocks_[bottom * wide + left];
    return static_cast<float>(empty) / static_cast<float>((right - left) * (bottom - top));
}

void Sketch::cover() {
    const auto wide = static_cast<std::size_t>(blocksAcross_);
    floors_.assign(wide * static_cast<std::size_t>(blocksDown_), kKept);
    for (std::size_t at = 0; at < nearest_.size(); ++at) {
        const auto [y, x] = std::div(static_cast<int>(at), picture_.width);
        float& floor = floors_[static_cast<std::size_t>(y / kBlock) * wide +
                               static_cast<std::size_t>(x / kBlock)];
        floor = std::min(floor, nearest_[at]);
    }
}

bool Sketch::hides(const Bounds& scene) const {
    const Blocks blocks = blocksOf(scene);
    if (blocks.empty()) {
        return true;
    }
    if (floors_.empty()) {
        return false;
    }
    const float top = blocks.nearest + kDecalLift;
    for (std::size_t y = blocks.top; y < blocks.bottom; ++y) {
        const std::span row =
            std::span(floors_).subspan(y * static_cast<std::size_t>(blocksAcross_));
        if (std::ranges::any_of(row.subspan(blocks.left, blocks.right - blocks.left),
                                [&](float floor) { return floor <= top; })) {
            return false;
        }
    }
    return true;
}

void Sketch::push(const Film& film) {
    Band& band = bands_[film.at / (static_cast<std::size_t>(picture_.width) * kBandRows)];
    band.films.push_back(film);
    if (band.films.size() >= band.most) {
        dropHidden(band);
    }
}

void Sketch::dropHidden(Band& band) {
    std::erase_if(band.films, [&](const Film& film) { return film.depth <= nearest_[film.at]; });
    band.most = std::max(kFewFilms, band.films.size() * 2);
}

void Sketch::settle(bool isLast) {
    for (std::size_t band = 0; band < bands_.size(); ++band) {
        settle(band, isLast);
    }
}

void Sketch::settle(std::size_t band, bool isLast) {
    std::vector<Film>& films = bands_[band].films;
    dropHidden(bands_[band]);
    std::ranges::stable_sort(films, [](const Film& a, const Film& b) {
        if (a.at != b.at || a.layer != b.layer) {
            return std::tie(a.at, a.layer) < std::tie(b.at, b.layer);
        }
        if (a.layer != Layer::Decal && a.depth != b.depth) {
            return a.depth < b.depth;
        }
        return a.rank < b.rank;
    });
    const std::size_t pixels = static_cast<std::size_t>(picture_.width) * kBandRows;
    const std::size_t end = std::min((band + 1) * pixels, nearest_.size());
    auto first = films.cbegin();
    for (std::size_t at = band * pixels; at < end; ++at) {
        const auto last =
            std::find_if(first, films.cend(), [&](const Film& film) { return film.at != at; });
        const bool isDrawn = nearest_[at] != kNothing || first != last;
        isEmpty_ = isEmpty_ && !isDrawn;
        if (nearest_[at] != kKept && (nearest_[at] != kNothing || isLast)) {
            picture_.pixels[at] = settled(at, {first, last});
            nearest_[at] = kKept;
        }
        first = last;
    }
    dropHidden(bands_[band]);
}

Color Sketch::settled(std::size_t at, std::span<const Film> films) {
    Seen out{solid_[at], nearest_[at] != kNothing ? 1.0F : 0.0F};
    const auto [y, x] = std::div(static_cast<int>(at), picture_.width);
    const float rise = toPicture_.direction({0, 1, 0}).z;
    float floor = nearest_[at];
    const auto sink = [&](float surface) {
        const float path = lightPath((surface - floor) / rise, day_);
        out = {under(water_->tone(x, y, path), out.color, day_), 1};
        floor = surface;
        showsWater_ = true;
    };
    std::optional<float> surface;
    if (const auto height = water_ ? water_->height(x, y) : std::nullopt) {
        surface = toPicture_.point({0, *height, 0}).z;
    }
    if (surface && *surface <= floor) {
        surface.reset();
    }
    const auto lay = [&](const Film& film) {
        if (film.isWater) {
            sink(film.depth);
        } else {
            out = blended(out, film.color, film.opacity);
        }
    };
    if (surface) {
        std::ranges::for_each(
            films | std::views::filter([&](const Film& film) { return film.depth <= *surface; }),
            lay);
        sink(*surface);
    }
    std::ranges::for_each(films | std::views::filter([&](const Film& film) {
                              return !surface || film.depth > *surface;
                          }),
                          lay);
    Color shown = shownAs(out.color, day_);
    shown[3] = static_cast<std::uint8_t>(std::lround(out.cover * 255));
    return shown;
}

void Sketch::fill(const std::array<Corner, 3>& corners, SurfaceColor& surface, const Paint& paint) {
    const auto& [p, q, r] = corners;
    const float area = edge(p.at, q.at, r.at.x, r.at.y);
    if (!(std::fabs(area) > kLeastArea)) {
        return;
    }
    const auto within = [](float value, int size) {
        return static_cast<int>(std::clamp(value, 0.0F, static_cast<float>(size)));
    };
    const int left = within(std::floor(std::min({p.at.x, q.at.x, r.at.x})), picture_.width);
    const int right = within(std::ceil(std::max({p.at.x, q.at.x, r.at.x})), picture_.width);
    const int top = within(std::floor(std::min({p.at.y, q.at.y, r.at.y})), picture_.height);
    const int bottom = within(std::ceil(std::max({p.at.y, q.at.y, r.at.y})), picture_.height);
    surface.setDetail(uvAreas({p.surface.uvs, q.surface.uvs, r.surface.uvs}, std::fabs(area)));
    const bool isCover = surface.isCover();
    const float lift = paint.layer == Layer::Decal ? kDecalLift : 0;
    const float size = std::fabs(area);
    const Side first(q.at, r.at, area);
    const Side second(r.at, p.at, area);
    const Side third(p.at, q.at, area);
    for (int y = top; y < bottom; ++y) {
        const float py = static_cast<float>(y) + kHalf;
        for (int x = left; x < right; ++x) {
            const float px = static_cast<float>(x) + kHalf;
            const float a = first.inside(px, py) / size;
            const float b = second.inside(px, py) / size;
            const float c = third.inside(px, py) / size;
            if (!first.holds(a) || !second.holds(b) || !third.holds(c)) {
                continue;
            }
            const std::size_t at = static_cast<std::size_t>(y * picture_.width + x);
            const float depth = a * p.at.z + b * q.at.z + c * r.at.z + lift;
            if (depth < nearest_[at] || (depth == nearest_[at] && paint.rank >= ranks_[at])) {
                continue;
            }
            if (paint.isWater) {
                push({.at = static_cast<std::uint32_t>(at),
                      .depth = depth,
                      .rank = paint.rank,
                      .isWater = true});
                continue;
            }
            const Vec3 shares{a, b, c};
            const SurfacePoint point = mixed(p.surface, q.surface, r.surface, shares);
            const Texel seen = surface.at(point);
            const bool isSolid = paint.layer == Layer::Solid && (!isCover || seen[3] >= kFullCover);
            const float least = paint.layer == Layer::Solid && !isCover ? paint.cut : kLeastFilm;
            if (seen[3] < least) {
                continue;
            }
            const SideLight side{mixed(p.light.around, q.light.around, r.light.around, shares),
                                 a * p.light.toward + b * q.light.toward + c * r.light.toward};
            Tone color = lightFrom(side, day_, leafLight(surface.clearAt(point)));
            for (std::size_t channel = 0; channel < color.size(); ++channel) {
                color[channel] *= seen[channel];
            }
            if (isSolid) {
                nearest_[at] = depth;
                ranks_[at] = paint.rank;
                solid_[at] = color;
                continue;
            }
            push({static_cast<std::uint32_t>(at), depth, color, std::fmin(seen[3], 1.0F),
                  isCover ? Layer::Blended : paint.layer, paint.rank});
        }
    }
}

Image Sketch::finish() {
    settle(true);
    return reduced(picture_, kSamples);
}

Image reduced(const Image& image, int by) {
    static const auto kLight = [] {
        std::array<float, 256> out{};
        for (std::size_t shown = 0; shown < out.size(); ++shown) {
            out[shown] = std::pow(static_cast<float>(shown) / 255, kGamma);
        }
        return out;
    }();
    Image out(image.width / by, image.height / by);
    for (int y = 0; y < out.height; ++y) {
        for (int x = 0; x < out.width; ++x) {
            Tone total{};
            int cover = 0;
            for (int row = y * by; row < (y + 1) * by; ++row) {
                for (int column = x * by; column < (x + 1) * by; ++column) {
                    const Color& pixel = image.at(column, row);
                    for (std::size_t channel = 0; channel < total.size(); ++channel) {
                        total[channel] += kLight[pixel[channel]] * static_cast<float>(pixel[3]);
                    }
                    cover += pixel[3];
                }
            }
            if (cover == 0) {
                out.at(x, y) = {0, 0, 0, 0};
                continue;
            }
            Color& color = out.at(x, y);
            for (std::size_t channel = 0; channel < total.size(); ++channel) {
                color[channel] = static_cast<std::uint8_t>(std::lround(
                    std::pow(total[channel] / static_cast<float>(cover), 1 / kGamma) * 255));
            }
            color[3] = static_cast<std::uint8_t>(
                std::lround(static_cast<float>(cover) / static_cast<float>(by * by)));
        }
    }
    return out;
}

}  // namespace stageforge
