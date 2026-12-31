#include "world/map_plants.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <numbers>
#include <utility>

#include "scene/own_look.hpp"
#include "world/world_info.hpp"

namespace stageforge {
namespace {

using stagekit::Bounds;
using stagekit::Matrix;
using stagekit::Scattered;
using stagekit::ScatterPatch;
using stagekit::Vec3;

constexpr float kFullPlace = 65535;
constexpr float kFullLean = 127;
constexpr float kFullPart = 255;
constexpr float kFullTurn = 256;
constexpr float kGamma = 2.2F;

bool isWhole(const ScatterPatch& patch) {
    const auto& [low, high] = patch.box;
    return std::isfinite(low.x + low.y + low.z + high.x + high.y + high.z) && low.x <= high.x &&
           low.y <= high.y && low.z <= high.z && std::isfinite(patch.sizes[0] + patch.sizes[1]);
}

Vec3 footOf(const ScatterPatch& patch, const Scattered& piece) {
    const Vec3 size = patch.box.size();
    return patch.box.low + Vec3{size.x * static_cast<float>(piece.place[0]) / kFullPlace,
                                size.y * static_cast<float>(piece.place[1]) / kFullPlace,
                                size.z * static_cast<float>(piece.place[2]) / kFullPlace};
}

Bounds around(const ScatterPatch& patch, const Bounds& model) {
    const Vec3 far{std::fmax(std::fabs(model.low.x), std::fabs(model.high.x)),
                   std::fmax(std::fabs(model.low.y), std::fabs(model.high.y)),
                   std::fmax(std::fabs(model.low.z), std::fabs(model.high.z))};
    const float reach =
        stagekit::length(far) * std::fmax(std::fabs(patch.sizes[0]), std::fabs(patch.sizes[1]));
    const Vec3 margin{reach, reach, reach};
    return {patch.box.low - margin, patch.box.high + margin};
}

stagekit::Tone colorOf(const Scattered& piece) {
    stagekit::Tone out{};
    for (std::size_t channel = 0; channel < out.size(); ++channel) {
        out[channel] = std::pow(static_cast<float>(piece.color[channel]) / kFullPart, kGamma);
    }
    return out;
}

std::size_t bytesOf(const std::vector<ScatterPatch>& patches) {
    std::size_t out = 0;
    for (const ScatterPatch& patch : patches) {
        out += sizeof(ScatterPatch) + patch.pieces.size() * sizeof(Scattered);
    }
    return out;
}

}  // namespace

Matrix placeOf(const ScatterPatch& patch, const Scattered& piece, const OpenPlace& open) {
    const float x = std::fmax(static_cast<float>(piece.lean[0]) / kFullLean, -1.0F);
    const float z = std::fmax(static_cast<float>(piece.lean[1]) / kFullLean, -1.0F);
    const Vec3 up = stagekit::normalized(Vec3{x, std::sqrt(std::fmax(1 - x * x - z * z, 0.0F)), z});
    const Vec3 right{1 - up.x * up.x / (1 + up.y), -up.x, -up.x * up.z / (1 + up.y)};
    const Vec3 ahead{right.z, -up.z, 1 - up.z * up.z / (1 + up.y)};
    const float turn = static_cast<float>(piece.turn) / kFullTurn * 2 * std::numbers::pi_v<float>;
    const auto sized = [&](std::uint8_t share) {
        return std::lerp(patch.sizes[0], patch.sizes[1], static_cast<float>(share) / kFullPart);
    };
    const float wide = sized(piece.width);
    return {(right * std::cos(turn) - ahead * std::sin(turn)) * wide, up * sized(piece.height),
            (right * std::sin(turn) + ahead * std::cos(turn)) * wide,
            open.inScene(footOf(patch, piece))};
}

std::set<std::string> MapPlants::unreadIn(RegionId region) const {
    const std::scoped_lock lock(mutex_);
    const auto found = unread_.find(region);
    return found != unread_.end() ? found->second : std::set<std::string>();
}

std::optional<Bounds> MapPlants::sizeOf(const stagekit::IWorlds& worlds, const ModelStep& step,
                                        ModelPool& models) {
    {
        const std::scoped_lock lock(mutex_);
        if (const auto found = sizes_.find(step); found != sizes_.end()) {
            return found->second;
        }
    }
    const auto loaded = models.get(worlds, step);
    std::optional<Bounds> size;
    if (loaded) {
        size = loaded->bounds().empty() ? Bounds()
                                        : Bounds{loaded->bounds().low * (1 / kUnitsPerMeter),
                                                 loaded->bounds().high * (1 / kUnitsPerMeter)};
    }
    const std::scoped_lock lock(mutex_);
    return sizes_.insert_or_assign(step, size).first->second;
}

MapPlants::Patches MapPlants::patchesOf(const stagekit::IWorlds& worlds, RegionId region,
                                        const OpenPlace& open) {
    {
        const std::scoped_lock lock(mutex_);
        if (const auto found = kept_.find(region); found != kept_.end()) {
            order_.use(region);
            return found->second;
        }
    }
    const auto start = std::chrono::steady_clock::now();
    std::vector<ScatterPatch> patches = worlds.scattered(open.world->regions.at(region).id);
    std::erase_if(patches, [](const ScatterPatch& patch) { return patch.nearest > 0; });
    auto out = std::make_shared<const std::vector<ScatterPatch>>(std::move(patches));
    const std::chrono::duration<double> spent = std::chrono::steady_clock::now() - start;
    if (out->empty()) {
        return out;
    }
    const std::scoped_lock lock(mutex_);
    kept_.insert_or_assign(region, out);
    order_.keep(region, {.seconds = spent.count(), .bytes = bytesOf(*out)});
    while (order_.bytes() > limit_) {
        if (const auto least = order_.takeLeast()) {
            kept_.erase(*least);
        }
    }
    return out;
}

std::vector<MapThing> MapPlants::read(const stagekit::IWorlds& worlds, RegionId region,
                                      const OpenPlace& open, ModelPool& models,
                                      const MapLens& lens) {
    std::vector<MapThing> out;
    Bounds extent;
    std::set<std::string> unread;
    const Patches patches = patchesOf(worlds, region, open);
    for (const ScatterPatch& patch : *patches) {
        if (patch.pieces.empty() || !isWhole(patch)) {
            continue;
        }
        const ModelName model{patch.model, {}};
        const std::optional<Bounds> size = sizeOf(worlds, {model, lens.steps}, models);
        if (!size) {
            unread.insert(patch.model);
        }
        if (!size || size->empty()) {
            continue;
        }
        const Bounds reach = around(patch, *size);
        extent.merge(reach);
        if (!meetsOnMap(reach, lens.shown)) {
            continue;
        }
        for (const Scattered& piece : patch.pieces) {
            const Matrix place = placeOf(patch, piece, open);
            MapThing thing{.model = model,
                           .place = place,
                           .look = ownLook(colorOf(piece)),
                           .box = boxAround(footOf(patch, piece), place, *size),
                           .nearest = patch.nearest,
                           .farthest = patch.farthest};
            if (isOnMap(thing, lens)) {
                out.push_back(std::move(thing));
            }
        }
    }
    extents_.set(region, extent);
    if (!unread.empty()) {
        const std::scoped_lock lock(mutex_);
        unread_[region].merge(unread);
    }
    return out;
}

}  // namespace stageforge
