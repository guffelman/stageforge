#include "world/map_view.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <ranges>
#include <string_view>

#include "scene/own_look.hpp"
#include "utility/hash.hpp"
#include "world/region_block.hpp"

namespace stageforge {
namespace {

using stagekit::Bounds;
using stagekit::PlacedObject;
using stagekit::Vec3;

constexpr unsigned kWideLevels = 4;
constexpr float kWideEye = 1024;
constexpr float kCloseEye = 512;
constexpr float kStepsCloser = 4;
constexpr float kLeastPixels = 0.5F;
constexpr float kInsideReach = 0.5F;
constexpr std::size_t kMostRounds = 16;
constexpr std::size_t kMostRegions = 3000;

Bounds shrunk(const Bounds& box, float by) {
    const Vec3 middle = box.center();
    const Vec3 half = box.size() * 0.5F;
    const Vec3 left{std::fmax(half.x - by, 0.0F), half.y, std::fmax(half.z - by, 0.0F)};
    return {middle - left, middle + left};
}

void thinOut(std::vector<RegionId>& regions) {
    if (regions.size() <= kMostRegions) {
        return;
    }
    for (std::size_t at = 0; at < kMostRegions; ++at) {
        regions[at] = regions[at * regions.size() / kMostRegions];
    }
    regions.resize(kMostRegions);
}

}  // namespace

MapLens lensFor(const MapSquare& whole, const MapTile& tile) {
    const MapSquare square = squareOf(whole, tile);
    const float pixelsPerMeter = static_cast<float>(kTilePixels) / square.size;
    const float eye = tile.level <= kWideLevels ? kWideEye : kCloseEye;
    const float distance = eye / pixelsPerMeter;
    return {columnOver(square), distance, pixelsPerMeter, distance / kStepsCloser};
}

Bounds boxAround(const Vec3& position, const stagekit::Matrix& place, const Bounds& model) {
    if (model.empty()) {
        return {position, position};
    }
    const Vec3 middle = position + place.direction(model.center());
    const Vec3 half = model.size() * 0.5F;
    Vec3 reach;
    for (const Vec3& side : {Vec3{half.x, 0, 0}, Vec3{0, half.y, 0}, Vec3{0, 0, half.z}}) {
        const Vec3 turned = place.direction(side);
        reach = reach + Vec3{std::fabs(turned.x), std::fabs(turned.y), std::fabs(turned.z)};
    }
    return {middle - reach, middle + reach};
}

std::uint64_t keyOf(const std::string& id) { return id.empty() ? 0 : Hash().add(id).value(); }

MapThing thingFrom(const PlacedObject& object, const Bounds& model, const OpenPlace& open) {
    const stagekit::Matrix place = placeOf(object, open);
    return {.model = {object.model, object.variation},
            .id = keyOf(object.id),
            .parent = object.parent == object.id ? 0 : keyOf(object.parent),
            .place = place,
            .look = ownLook(object),
            .box = boxAround(object.position, place, model),
            .nearest = object.nearest,
            .farthest = object.farthest};
}

bool isOnMap(const MapThing& thing, const MapLens& lens) {
    return thing.width() * lens.pixelsPerMeter >= kLeastPixels && meetsOnMap(thing.box, lens.shown);
}

Bounds MapCast::add(const stagekit::Place& read, const OpenPlace& open, const MapLens& lens) {
    std::unordered_map<std::string_view, const stagekit::PlaceModel*> models;
    for (const stagekit::PlaceModel& model : read.models) {
        models.emplace(model.id, &model);
    }
    Bounds extent;
    for (const PlacedObject& object : read.objects) {
        if (!hasSpot(object)) {
            continue;
        }
        if (!object.id.empty()) {
            nearest_.insert_or_assign(keyOf(object.id), object.nearest);
        }
        const auto found = models.find(object.model);
        if (found == models.end() || !found->second->readable) {
            continue;
        }
        MapThing thing = thingFrom(object, found->second->bounds, open);
        extent.merge(thing.box);
        if (object.farthest > 0 && isOnMap(thing, lens)) {
            things_.push_back(std::move(thing));
        }
    }
    return extent;
}

void MapCast::add(std::vector<MapThing> plants) {
    std::ranges::move(plants, std::back_inserter(things_));
}

std::optional<float> MapCast::nearestOf(std::uint64_t id) const {
    const auto found = nearest_.find(id);
    return found != nearest_.end() ? std::optional(found->second) : std::nullopt;
}

std::vector<MapRound> roundsFor(const RegionIndex& regions, const MapLens& lens) {
    std::vector<MapRound> out(kMostRounds);
    float distance = lens.distance;
    for (MapRound& round : out) {
        round.distance = distance;
        distance /= 2;
    }
    for (RegionId id = 0; id < regions.size(); ++id) {
        const stagekit::WorldRegion& region = regions.at(id);
        if ((region.objects == 0 && !lens.isClose()) || !region.condition.empty() ||
            !meetsOnMap(region.seenFrom, lens.shown)) {
            continue;
        }
        const Vec3 half = region.seenFrom.size() * 0.5F;
        const float reach = std::max(half.x, half.z);
        const auto round =
            std::ranges::find_if(out, [&](const MapRound& one) { return reach >= one.distance; });
        if (round != out.end() &&
            meetsOnMap(shrunk(region.seenFrom, round->distance * kInsideReach), lens.shown)) {
            round->regions.push_back(id);
        }
    }
    if (!lens.isClose()) {
        std::ranges::for_each(out | std::views::drop(1), thinOut, &MapRound::regions);
    }
    while (out.size() > 1 && out.back().regions.empty()) {
        out.pop_back();
    }
    return out;
}

}  // namespace stageforge
