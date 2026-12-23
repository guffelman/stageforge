#include "editor/scene_view.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>

#include "editor/gizmo.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;
using Tint = std::array<float, 4>;

constexpr float kMarkerHalf = 35;
constexpr float kHiddenMarkerHalf = 18;
constexpr float kMinHalf = 8;
constexpr Tint kSelectedTint{1, 0.55F, 0.12F, 0.4F};

constexpr Tint kActorTint{0.18F, 0.78F, 0.80F, 0.9F};
constexpr std::array<std::pair<std::string_view, Tint>, 6> kMarkerTints{{
    {"PLYR", {0.30F, 0.85F, 0.40F, 0.9F}},
    {kModelList, {0.56F, 0.71F, 0.45F, 0.9F}},
    {"TRE", {0.95F, 0.72F, 0.20F, 0.9F}},
    {"Doo", {0.36F, 0.56F, 0.98F, 0.9F}},
    {"SCO", {0.72F, 0.46F, 0.95F, 0.9F}},
    {"TGSC", {0.72F, 0.46F, 0.95F, 0.9F}},
}};

Tint markerTint(const std::string& list) {
    const auto found = std::ranges::find_if(
        kMarkerTints, [&](const auto& entry) { return list.starts_with(entry.first); });
    return found != kMarkerTints.end() ? found->second : kActorTint;
}

Instance toInstance(const Clump& clump, const Tint& tint) {
    const auto& [r, g, b] = clump.ambient;
    return {stagekit::Placement{clump.position, {}, clump.scale}.matrix().cells(),
            tint,
            {r, g, b, static_cast<float>(clump.phase + 1)}};
}

std::optional<float> hitMesh(const Ray& ray, const stagekit::Bounds& bounds,
                             const std::vector<stagekit::Triangle>& triangles) {
    // The margin keeps a flat floor from being a box without height.
    if (!hitBox(ray, bounds.center(), bounds.size() * 0.5F + Vec3{1, 1, 1})) {
        return std::nullopt;
    }
    std::optional<float> nearest;
    for (const stagekit::Triangle& triangle : triangles) {
        const auto distance = hitTriangle(ray, triangle);
        if (distance && (!nearest || *distance < *nearest)) {
            nearest = distance;
        }
    }
    return nearest;
}

}  // namespace

float yawDegrees(const Object& object) {
    return static_cast<float>(object.angle[1]) * stagekit::kDegreesPerUnit;
}

void SceneView::reset() {
    collision_.clear();
    models_.clear();
    plants_ = {};
    rooms_ = Rooms(scene_);
    setLayer(scene_.firstLayer());
}

void SceneView::addRoom(RoomData room) {
    plants_.setGround(room.room, room.solid);
    collision_[room.room] = {std::move(room.solid), room.mesh.bounds};
}

void SceneView::addActor(const ActorData& actor) {
    models_[actor.key] = {actor.bounds, actor.scale, nullptr};
}

void SceneView::setCustomStage(const CustomStage& stage) {
    for (const auto& [key, model] : stage.models) {
        models_[key] = {model->data.bounds, 1, model};
    }
    plants_.setGround(0, stage.solid());
}

void SceneView::setLayer(std::optional<unsigned> layer) {
    layer_ = layer;
    lighting_ = Lighting(scene_, layer.value_or(0));
}

std::optional<unsigned> SceneView::roomOf(const Object& object) const {
    return scene_.files()[object.file].room;
}

const stagekit::Bounds* SceneView::roomBounds(unsigned room) const {
    const auto found = collision_.find(room);
    return found != collision_.end() ? &found->second.bounds : nullptr;
}

bool SceneView::shows(const Object& object) const {
    const auto layer = layerOf(object.tag);
    return (!layer || !layer_ || layer == layer_) && rooms_.shows(roomOf(object));
}

std::optional<SceneView::PlacedModel> SceneView::findModel(const Object& object) const {
    if (object.isModel()) {
        const auto found = models_.find(modelKey(object.model));
        if (found == models_.end()) {
            return std::nullopt;
        }
        return PlacedModel{found->first, &found->second, object.scale};
    }
    const ActorModel* actor = actorModels_.find(object);
    if (actor == nullptr) {
        return std::nullopt;
    }
    const auto found = models_.find(actor->key);
    if (found == models_.end()) {
        return std::nullopt;
    }
    const float scale = found->second.scale;
    return PlacedModel{found->first, &found->second,
                       actor->usesScale ? object.scale * scale : Vec3{scale, scale, scale}};
}

bool SceneView::showsPlants(const Object& object) const {
    return isPlant(object) && models_.contains(plantKey(Plant::Grass));
}

unsigned SceneView::lightRoom(const Object& object) const {
    return roomOf(object).value_or(rooms_.current().value_or(0));
}

const PlantGroup& SceneView::plants(const Object& object) const {
    return plants_.get(object, lightRoom(object));
}

SceneView::Box SceneView::boundingBox(const Object& object) const {
    if (showsPlants(object)) {
        const stagekit::Bounds& bounds = plants(object).bounds;
        return {bounds.center(), bounds.size() * 0.5F};
    }
    const auto placed = findModel(object);
    if (!placed || placed->model->bounds.empty()) {
        const float half = actorModels_.hidden(object) ? kHiddenMarkerHalf : kMarkerHalf;
        return {object.position + Vec3{0, half, 0}, {half, half, half}};
    }
    const stagekit::Bounds& bounds = placed->model->bounds;
    const Vec3 scale = placed->scale;
    const Vec3 half = bounds.size() * 0.5F;
    const stagekit::Placement turn{{}, {0, yawDegrees(object), 0}, scale};
    return {object.position + turn.matrix().direction(bounds.center()),
            {std::fmax(half.x * scale.x, kMinHalf), std::fmax(half.y * scale.y, kMinHalf),
             std::fmax(half.z * scale.z, kMinHalf)}};
}

std::optional<SceneView::Hit> SceneView::ground(const Ray& ray,
                                                std::optional<ObjectId> skipped) const {
    std::optional<Hit> best;
    const auto offer = [&](std::optional<float> distance, unsigned room,
                           std::optional<ObjectId> model) {
        if (distance && (!best || *distance < best->distance)) {
            best = Hit{*distance, room, model};
        }
    };
    for (const auto& [id, object] : scene_.objects()) {
        if (!object.isModel() || id == skipped) {
            continue;
        }
        if (const auto placed = findModel(object)) {
            const stagekit::Matrix inverse = object.placement().matrix().inverse();
            const Ray local{inverse.point(ray.origin), inverse.direction(ray.direction)};
            offer(hitMesh(local, placed->model->bounds, placed->model->custom->triangles), 0, id);
        }
    }
    for (const auto& [room, collision] : collision_) {
        if (rooms_.shows(room)) {
            offer(hitMesh(ray, collision.bounds, collision.triangles), room, std::nullopt);
        }
    }
    return best;
}

std::optional<ObjectId> SceneView::pick(const Ray& ray) const {
    float nearest = std::numeric_limits<float>::infinity();
    std::optional<ObjectId> best;
    if (const auto wall = ground(ray)) {
        // A marker half inside the ground can still be clicked.
        nearest = wall->distance + kMarkerHalf * 2;
        best = wall->model;
    }
    for (const auto& [id, object] : scene_.objects()) {
        if (!shows(object) || (object.isModel() && findModel(object))) {
            continue;
        }
        const Box box = boundingBox(object);
        const auto distance =
            hitBox(ray, box.center, box.half, showsPlants(object) ? 0 : yawDegrees(object));
        if (distance && *distance < nearest) {
            nearest = *distance;
            best = id;
        }
    }
    return best;
}

std::vector<InstanceGroup> SceneView::groups(std::optional<ObjectId> selected) const {
    std::map<std::pair<std::string_view, unsigned>, std::vector<Instance>> models;
    std::map<std::pair<Plant, unsigned>, std::vector<Instance>> plantModels;
    for (const auto& [id, object] : scene_.objects()) {
        if (!shows(object)) {
            continue;
        }
        const Tint tint = id == selected ? kSelectedTint : Tint{};
        const unsigned light = lightRoom(object);
        if (showsPlants(object)) {
            for (const Clump& clump : plants(object).clumps) {
                plantModels[{clump.plant, light}].push_back(toInstance(clump, tint));
            }
        } else if (const auto placed = findModel(object)) {
            stagekit::Placement placement = object.placement();
            placement.scale = placed->scale;
            models[{placed->key, light}].push_back({placement.matrix().cells(), tint});
        }
    }
    std::vector<InstanceGroup> out;
    out.reserve(models.size() + plantModels.size());
    for (auto& [group, instances] : models) {
        const auto& [key, room] = group;
        out.push_back({std::string(key), room, std::move(instances),
                       key.starts_with(kModelPrefix) ? LightKind::Ground : LightKind::Actor});
    }
    for (auto& [group, instances] : plantModels) {
        const auto& [plant, room] = group;
        const bool grass = plant == Plant::Grass || plant == Plant::WaterGrass;
        out.push_back({plantKey(plant), room, std::move(instances),
                       grass ? LightKind::Grass : LightKind::Actor});
    }
    return out;
}

std::vector<Instance> SceneView::markers(std::optional<ObjectId> selected) const {
    std::vector<Instance> out;
    for (const auto& [id, object] : scene_.objects()) {
        if (!shows(object) || showsPlants(object) || findModel(object)) {
            continue;
        }
        const Tint tint = id == selected ? kSelectedTint : markerTint(object.tag);
        const float yaw = yawDegrees(object);
        const Box marker = boundingBox(object);
        const Vec3 nose =
            stagekit::Placement{{}, {0, yaw, 0}}.matrix().direction({0, 0, marker.half.z * 1.4F});
        out.push_back(box(marker.center, marker.half, tint, yaw, kWireMode));
        out.push_back(box(marker.center + nose, marker.half * 0.2F, tint, yaw));
    }
    return out;
}

}  // namespace stageforge
