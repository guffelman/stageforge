#include "scene/building.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <ranges>
#include <string_view>

#include "scene/hit.hpp"
#include "stagekit/utility/angles.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

const std::string kOwnWhole = "own/";
constexpr float kLeastHigh = 2.5F;
constexpr float kLeastWide = 3;

}  // namespace

OwnWholes::OwnWholes(const Scene& scene) {
    for (const Object& object : std::views::values(scene.objects())) {
        if (object.isProp()) {
            taken_.insert(object.prop->whole);
        }
    }
}

std::string OwnWholes::nameFor(const std::string& whole) {
    if (whole.empty()) {
        return {};
    }
    const auto [found, isNew] = names_.emplace(whole, std::string());
    while (isNew && !taken_.insert(found->second = kOwnWhole + std::to_string(next_)).second) {
        ++next_;
    }
    return found->second;
}

std::vector<ObjectId> partsOf(const Scene& scene, ObjectId id, bool whole) {
    const Object* chosen = scene.find(id);
    if (chosen == nullptr || !chosen->isProp() || chosen->prop->whole.empty()) {
        return {id};
    }
    std::vector<ObjectId> out;
    for (const auto& [other, object] : scene.objects()) {
        if (other != id && object.isProp() && object.prop->whole == chosen->prop->whole) {
            out.push_back(other);
        }
    }
    if (!whole && out.size() > 1) {
        return {id};
    }
    out.push_back(id);
    return out;
}

const Object* mainOf(std::span<const Object* const> pieces) {
    if (pieces.empty() || !pieces.front()->isProp() || pieces.front()->prop->whole.empty()) {
        return nullptr;
    }
    const Object* found = nullptr;
    for (const Object* piece : pieces) {
        if (!piece->isProp() || piece->prop->whole != pieces.front()->prop->whole) {
            return nullptr;
        }
        if (piece->prop->nearest > 0) {
            continue;
        }
        if (found != nullptr) {
            return nullptr;
        }
        found = piece;
    }
    return found;
}

Object carriedAlong(Object standIn, const Object& before, const Object& after) {
    const float yaw = before.placement().degrees.y;
    const Vec3 ratio{after.scale.x / before.scale.x, after.scale.y / before.scale.y,
                     after.scale.z / before.scale.z};
    const Vec3 offset = rotateY(standIn.position - before.position, -yaw);
    standIn.position =
        after.position + rotateY({offset.x * ratio.x, offset.y * ratio.y, offset.z * ratio.z},
                                 after.placement().degrees.y);
    const Vec3 turn = after.placement().degrees - before.placement().degrees;
    const Vec3 degrees = standIn.placement().degrees + turn;
    standIn.angle = {stagekit::toAngle(degrees.x), stagekit::toAngle(degrees.y),
                     stagekit::toAngle(degrees.z)};
    standIn.scale = {standIn.scale.x * ratio.x, standIn.scale.y * ratio.y,
                     standIn.scale.z * ratio.z};
    return standIn;
}

std::vector<Building> buildingsOf(const Scene& scene, const OpenPlace& open) {
    std::map<std::string_view, Building> wholes;
    std::vector<Building> out;
    for (const auto& [id, object] : scene.objects()) {
        const auto size = open.sizes.find(object.model);
        if (!object.isProp() || size == open.sizes.end()) {
            continue;
        }
        const bool isAlone = object.prop->whole.empty();
        Building& building = isAlone ? out.emplace_back() : wholes[object.prop->whole];
        const stagekit::Matrix place = object.placement().matrix();
        stagekit::Bounds bounds;
        for (int corner = 0; corner < 8; ++corner) {
            const auto& [low, high] = size->second;
            bounds.add(
                place.point({(corner & 1) != 0 ? high.x : low.x, (corner & 2) != 0 ? high.y : low.y,
                             (corner & 4) != 0 ? high.z : low.z}));
        }
        if (building.parts == 0 || object.prop->nearest == 0) {
            building.id = id;
        }
        ++building.parts;
        building.bounds.add(bounds.low);
        building.bounds.add(bounds.high);
    }
    std::ranges::copy(std::views::values(wholes), std::back_inserter(out));
    std::erase_if(out, [](const Building& building) {
        const Vec3 size = building.bounds.size() * (1 / kUnitsPerMeter);
        return size.y < kLeastHigh || std::fmin(size.x, size.z) < kLeastWide;
    });
    std::ranges::sort(out, std::ranges::greater(), [](const Building& building) {
        const Vec3 size = building.bounds.size();
        return size.x * size.y * size.z;
    });
    return out;
}

}  // namespace stageforge
