#include "editor/picker.hpp"

#include <algorithm>
#include <array>
#include <iterator>

#include "courage/level/angles.hpp"
#include "courage/level/exits.hpp"
#include "scene/hit.hpp"
#include "scene/level.hpp"
#include "world/world_picker.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kMarkerReach = 70;
constexpr float kPickReach = kFarthest * kUnitsPerMeter;

std::optional<float> hitMesh(const Ray& ray, const stagekit::Bounds& bounds,
                             const stagekit::Collision& mesh, Picker::Layer layer,
                             Faces faces = Faces::Both) {
    if (!hitBox(ray, bounds.center(), bounds.size() * 0.5F + Vec3{1, 1, 1})) {
        return std::nullopt;
    }
    std::optional<float> nearest;
    for (const stagekit::Triangle& triangle : mesh.triangles) {
        if (layer == Picker::Layer::DryFloor && mesh.surfaces.rows.at(triangle.surface).water) {
            continue;
        }
        nearest = nearer(nearest, hitTriangle(ray, triangle.corners, faces));
    }
    return nearest;
}

std::optional<float> hitModel(const Ray& ray, const SceneView::Model& model, Picker::Layer layer,
                              Faces faces) {
    if (model.custom != nullptr) {
        return hitMesh(ray, model.bounds, model.custom->source->shape, layer, faces);
    }
    const Vec3 half = model.bounds.size() * 0.5F + Vec3{1, 1, 1};
    return hitBox(ray, model.bounds.center(), half) ? hitShape(ray, *model.shape, faces)
                                                    : std::nullopt;
}

bool isIn(Picker::Layer layer, ModelUse use) {
    switch (use) {
        case ModelUse::Solid: return true;
        case ModelUse::Water: return layer != Picker::Layer::DryFloor;
        case ModelUse::Shown:
        case ModelUse::Creature:
        case ModelUse::Barrier: return layer == Picker::Layer::Everything;
    }
    return false;
}

std::array<Vec3, 8> cornersOf(const Vec3& half) {
    std::array<Vec3, 8> out;
    for (std::size_t index = 0; index < out.size(); ++index) {
        out[index] = {(index & 1) != 0 ? half.x : -half.x, (index & 2) != 0 ? half.y : -half.y,
                      (index & 4) != 0 ? half.z : -half.z};
    }
    return out;
}

}  // namespace

Picker::Layer Picker::floorFor(const Object& object) {
    return object.isSpawn() || isExitArea(object) ? Layer::DryFloor : Layer::Floor;
}

bool Picker::isShownModel(const Object& object) const {
    return (object.isModel() || (object.isProp() && view_.shows(object))) &&
           view_.findModel(object);
}

std::optional<Picker::Hit> Picker::ground(const Ray& ray, const std::set<ObjectId>& skipped,
                                          Layer layer) const {
    Nearest<Hit> nearest;
    for (const auto& [id, object] : scene_.objects()) {
        if (!isShownModel(object) || !isIn(layer, object.use) || skipped.contains(id)) {
            continue;
        }
        const SceneView::Model& model = *view_.findModel(object)->model;
        const Ray local = ray.inside(object.placement().matrix());
        const Faces faces = object.plan ? Faces::Front : Faces::Both;
        nearest.offer(hitModel(local, model, layer, faces), {.model = id});
    }
    for (const auto& [room, collision] : view_.collision()) {
        if (view_.rooms().shows(room)) {
            const Ray local = ray.inside(view_.rooms().shift(room));
            nearest.offer(hitMesh(local, collision.bounds, collision.mesh, layer), {.room = room});
        }
    }
    if (view_.hasWorld()) {
        const StockPick pick{.farthest = std::min(nearest.distance, kPickReach),
                             .boxes = layer == Layer::Everything && view_.showsMissing()};
        if (const auto stock = hitWorld(world_->stream(), ray, pick)) {
            nearest.offer(stock->distance, {.stock = stock->object});
        }
    }
    if (nearest.value) {
        nearest.value->distance = nearest.distance;
    }
    return nearest.value;
}

std::optional<ObjectId> Picker::pickArea(const Ray& ray, float reach) const {
    Nearest<ObjectId> nearest{.distance = reach};
    for (const auto& [id, object] : scene_.objects()) {
        if (!view_.isArea(object) || !view_.shows(object)) {
            continue;
        }
        const auto [center, half] = view_.boundingBox(object);
        const auto distance =
            hitBox(ray.inside(view_.shift(object)), center, half, yawDegrees(object));
        const bool standingInside = distance == 0.0F;
        if (!standingInside) {
            nearest.offer(distance, id);
        }
    }
    return nearest.value;
}

std::optional<ObjectId> Picker::pick(const Ray& ray) const {
    const auto wall = ground(ray, {}, Layer::Everything);
    Nearest<ObjectId> nearest;
    if (wall) {
        nearest.distance = wall->distance + kMarkerReach;
    }
    const float reach = nearest.distance;
    for (const auto& [id, object] : scene_.objects()) {
        if (!view_.shows(object) || view_.isArea(object) || isShownModel(object)) {
            continue;
        }
        if (object.isProp()) {
            const auto [middle, reach] = view_.propBox(object);
            const auto distance = hitBox(ray.inside(object.placement().matrix()), middle, reach);
            if (view_.showsBox(object) && distance != 0.0F) {
                nearest.offer(distance, id);
            }
            continue;
        }
        const auto [center, half] = view_.boundingBox(object);
        const float yaw = view_.showsPlants(object) ? 0 : yawDegrees(object);
        nearest.offer(hitBox(ray.inside(view_.shift(object)), center, half, yaw), id);
    }
    if (nearest.value) {
        return nearest.value;
    }
    const auto area = pickArea(ray, reach);
    if (area || !wall) {
        return area;
    }
    return wall->stock ? world_->take(*wall->stock) : wall->model;
}

std::vector<ObjectId> Picker::inside(const ScreenBox& area, const CameraView& camera) const {
    std::vector<ObjectId> out;
    for (const auto& [id, object] : scene_.objects()) {
        if (object.isFixed() || !view_.shows(object)) {
            continue;
        }
        const auto box = view_.boundingBox(object);
        const stagekit::Matrix shift = view_.shift(object);
        const auto isInside = [&](const Vec3& corner) {
            const Vec3 place = box.center + rotateY(corner, yawDegrees(object));
            const auto point = camera.project(shift.point(place));
            return point && area.contains(*point);
        };
        if (std::ranges::all_of(cornersOf(box.half), isInside)) {
            out.push_back(id);
        }
    }
    if (view_.hasWorld()) {
        std::ranges::copy(
            world_->take(stockInside(world_->stream(), area, camera, WorldObjects::kMostTaken + 1)),
            std::back_inserter(out));
    }
    return out;
}

}  // namespace stageforge
