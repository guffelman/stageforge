#include "assets/room_parts.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

#include "stagekit/stage/stage.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using stagekit::Bounds;
using stagekit::Vec3;

constexpr float kLand = 4000;
constexpr float kReach = 1.2F;
constexpr float kTouching = 10;
constexpr float kLargest = 2.5F;
constexpr float kSolidGap = 60;

float largest(const Vec3& size) { return std::max({size.x, size.y, size.z}); }

bool touches(const Bounds& a, const Bounds& b, float gap) {
    return a.low.x - gap <= b.high.x && b.low.x - gap <= a.high.x && a.low.y - gap <= b.high.y &&
           b.low.y - gap <= a.high.y && a.low.z - gap <= b.high.z && b.low.z - gap <= a.high.z;
}

bool holds(const Bounds& bounds, const Vec3& p, float gap) {
    return p.x >= bounds.low.x - gap && p.x <= bounds.high.x + gap && p.y >= bounds.low.y - gap &&
           p.y <= bounds.high.y + gap && p.z >= bounds.low.z - gap && p.z <= bounds.high.z + gap;
}

std::array<Vec3, 3> cornersOf(const stagekit::Mesh& mesh, std::size_t triangle) {
    const auto at = [&](std::size_t corner) {
        return mesh.vertices[triangle * 3 + corner].position;
    };
    return {at(0), at(1), at(2)};
}

Vec3 middle(const std::array<Vec3, 3>& corners) {
    return (corners[0] + corners[1] + corners[2]) * (1.0F / 3);
}

}  // namespace

RoomParts::RoomParts(const stagekit::RoomAssets& assets, const stagekit::Placement& place)
    : collision_(assets.collision), place_(place.matrix()) {
    for (const auto& [name, model] : assets.models) {
        const unsigned slot = stagekit::modelSlot(name);
        models_[slot] = model;
        std::size_t number = 0;
        for (Part& part : stagekit::shapes::parts(model)) {
            parts_[{slot, number++}] = std::move(part);
        }
    }
}

const RoomParts::Part& RoomParts::find(const PartId& id) const {
    const auto part = parts_.find(id);
    if (part == parts_.end()) {
        stagekit::fail("this room has no part {} in model {}", id.part, id.slot);
    }
    return part->second;
}

std::optional<float> RoomParts::hitPart(const Ray& ray, const PartId& id, const Part& part) const {
    if (!hitBox(ray, part.bounds.center(), part.bounds.size() * 0.5F + Vec3{1, 1, 1})) {
        return std::nullopt;
    }
    const stagekit::Mesh& mesh = meshOf(id, part);
    Nearest<float> nearest;
    for (const std::size_t triangle : part.triangles) {
        const auto distance = hitTriangle(ray, cornersOf(mesh, triangle));
        nearest.offer(distance, distance.value_or(0));
    }
    return nearest.value;
}

Nearest<PartId> RoomParts::hit(const Ray& ray) const {
    const stagekit::Matrix inverse = place_.inverse();
    const Ray local{inverse.point(ray.origin), inverse.direction(ray.direction)};
    Nearest<PartId> nearest;
    for (const auto& [id, part] : parts_) {
        nearest.offer(hitPart(local, id, part), id);
    }
    return nearest;
}

std::set<PartId> RoomParts::around(const PartId& start) const {
    std::set<PartId> out{start};
    Bounds whole = find(start).bounds;
    if (std::max(whole.size().x, whole.size().z) > kLand) {
        return out;
    }
    const Vec3 center = whole.center();
    const float size = largest(whole.size());
    const auto belongs = [&](const Bounds& bounds) {
        const Vec3 away = bounds.center() - center;
        return largest(bounds.size()) <= size * kLargest &&
               std::hypot(away.x, away.z) <= size * kReach && touches(whole, bounds, kTouching);
    };
    for (std::size_t before = 0; before != out.size();) {
        before = out.size();
        for (const auto& [id, part] : parts_) {
            if (!out.contains(id) && belongs(part.bounds)) {
                out.insert(id);
                whole.merge(part.bounds);
            }
        }
    }
    return out;
}

Bounds RoomParts::bounds(const std::set<PartId>& parts) const {
    Bounds out;
    for (const PartId& id : parts) {
        out.merge(find(id).bounds);
    }
    return out;
}

stagekit::Model RoomParts::model(const std::set<PartId>& parts,
                                 const stagekit::Matrix& place) const {
    std::map<unsigned, std::vector<Part>> chosen;
    for (const PartId& id : parts) {
        chosen[id.slot].push_back(find(id));
    }
    stagekit::ModelBatch batch;
    for (const auto& [slot, taken] : chosen) {
        batch.add(stagekit::shapes::take(models_.at(slot), taken), place);
    }
    return batch.model();
}

std::vector<Vec3> RoomParts::samples(const std::set<PartId>& parts) const {
    std::vector<Vec3> out;
    for (const PartId& id : parts) {
        const Part& part = find(id);
        const stagekit::Mesh& mesh = meshOf(id, part);
        for (const std::size_t triangle : part.triangles) {
            const auto corners = cornersOf(mesh, triangle);
            out.insert(out.end(), corners.begin(), corners.end());
            out.push_back(middle(corners));
        }
    }
    return out;
}

stagekit::Collision RoomParts::collision(const std::set<PartId>& parts,
                                         const stagekit::Matrix& place) const {
    const Bounds box = bounds(parts);
    const std::vector<Vec3> drawn = samples(parts);
    const auto isDrawn = [&](const stagekit::Triangle& triangle) {
        const Vec3 center = middle(triangle.corners);
        const float reach = kSolidGap + std::sqrt(triangle.area());
        return std::ranges::any_of(
            drawn, [&](const Vec3& point) { return stagekit::length(point - center) < reach; });
    };
    stagekit::Collision out;
    out.surfaces = collision_.surfaces;
    for (stagekit::Surface& row : out.surfaces.rows) {
        row = row.withoutLinks();
    }
    for (const stagekit::Triangle& triangle : collision_.triangles) {
        const bool inside = std::ranges::all_of(
            triangle.corners, [&](const Vec3& corner) { return holds(box, corner, kSolidGap); });
        if (inside && isDrawn(triangle)) {
            out.triangles.push_back(triangle);
        }
    }
    for (stagekit::Triangle& triangle : out.triangles) {
        for (Vec3& corner : triangle.corners) {
            corner = place.point(corner);
        }
    }
    return out;
}

}  // namespace stageforge
