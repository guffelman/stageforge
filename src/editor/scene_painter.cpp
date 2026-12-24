#include "editor/scene_painter.hpp"

#include <cmath>
#include <map>
#include <numbers>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>

#include "assets/piece_source.hpp"
#include "editor/gizmo.hpp"
#include "scene/angles.hpp"
#include "scene/exits.hpp"
#include "scene/object_kind.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;
using Tint = std::array<float, 4>;

constexpr Tint kSelectedTint{1, 0.55F, 0.12F, 0.4F};
constexpr float kLineHalf = 3;
constexpr float kDegrees = 180 / std::numbers::pi_v<float>;
constexpr Tint kBarrierTint{0.95F, 0.25F, 0.22F, 0.6F};
constexpr std::array<Tint, kKindNames.size()> kKindTints{{
    {0.30F, 0.85F, 0.40F, 0.9F},
    {0.95F, 0.38F, 0.80F, 0.9F},
    {0.18F, 0.78F, 0.80F, 0.9F},
    {0.36F, 0.56F, 0.98F, 0.9F},
    {0.95F, 0.72F, 0.20F, 0.9F},
    {0.72F, 0.46F, 0.95F, 0.9F},
    {0.56F, 0.71F, 0.45F, 0.9F},
    {0.95F, 0.38F, 0.80F, 0.9F},
    {0.96F, 0.83F, 0.37F, 0.9F},
    {0.98F, 0.62F, 0.25F, 0.9F},
}};

Tint markerTint(const Object& object) {
    return kKindTints[static_cast<std::size_t>(kindOf(object))];
}

Instance line(const Vec3& from, const Vec3& to, const Tint& tint) {
    const Vec3 along = to - from;
    const float yaw = std::atan2(along.x, along.z) * kDegrees;
    const float pitch = -std::atan2(along.y, std::hypot(along.x, along.z)) * kDegrees;
    const Vec3 half{kLineHalf, kLineHalf, stagekit::length(along) / 2};
    return {stagekit::Placement{(from + to) * 0.5F, {pitch, yaw, 0}, half}.matrix().cells(),
            {tint[0], tint[1], tint[2], kSolidMode}};
}

Instance shifted(Instance instance, const stagekit::Matrix& by) {
    instance.place = (by * stagekit::Matrix(instance.place)).cells();
    return instance;
}

Instance toInstance(const Clump& clump, const Tint& tint) {
    const auto& [r, g, b] = clump.ambient;
    return {stagekit::Placement{clump.position, {}, clump.scale}.matrix().cells(),
            tint,
            {r, g, b, static_cast<float>(clump.phase + 1)}};
}

template <typename Key>
using Batches = std::map<std::pair<Key, unsigned>, std::vector<Instance>>;

std::string keyOf(Plant plant) { return plantKey(plant); }
std::string keyOf(std::string_view model) { return std::string(model); }

Tint modelTint(const Object& object) {
    return object.use == ModelUse::Barrier ? kBarrierTint : Tint{};
}

LightKind lightOf(Plant plant) {
    const bool grass = plant == Plant::Grass || plant == Plant::WaterGrass;
    return grass ? LightKind::Grass : LightKind::Actor;
}

LightKind lightOf(std::string_view model) {
    return model.starts_with(kModelPrefix) ? LightKind::Ground : LightKind::Actor;
}

void add(const PlantGroup& plants, unsigned room, const Tint& tint, Batches<Plant>& out) {
    for (const Clump& clump : plants.clumps) {
        out[{clump.plant, room}].push_back(toInstance(clump, tint));
    }
}

void add(const SceneView::Pose& look, const Object& object, unsigned room, const Tint& tint,
         std::vector<InstanceGroup>& out) {
    const Instance instance{stagekit::Placement{object.position}.matrix().cells(), tint};
    for (std::size_t index = 0; index < look.keys.size(); ++index) {
        const stagekit::LiveModel& model = look.heard->models[index];
        out.push_back({.key = look.keys[index],
                       .room = room,
                       .instances = {instance},
                       .bones = model.bones,
                       .visibleShapes = model.visibleShapes});
    }
}

template <typename Key>
void moveInto(std::vector<InstanceGroup>& out, Batches<Key> batches) {
    for (auto& [batch, instances] : batches) {
        const auto& [key, room] = batch;
        out.push_back({keyOf(key), room, std::move(instances), lightOf(key)});
    }
}

}  // namespace

std::vector<InstanceGroup> ScenePainter::groups(const std::set<ObjectId>& selected) const {
    if (view_.showsAsset()) {
        return {{.key = kAssetKey, .instances = {Instance{}}}};
    }
    Batches<std::string_view> models;
    Batches<Plant> plants;
    std::vector<InstanceGroup> out;
    const auto draw = [&](const Object& object, const Tint& tint) {
        const unsigned room = view_.lightRoom(object);
        if (view_.showsPlants(object)) {
            add(view_.plants(object), room, tint, plants);
        } else if (const SceneView::Pose* look = view_.pose(object.id);
                   look != nullptr &&
                   !(view_.previews(object.id) && selected.contains(object.id))) {
            add(*look, object, room, tint, out);
        } else if (const auto placed = view_.findModel(object)) {
            stagekit::Placement placement = object.placement();
            placement.scale = placed->scale;
            models[{placed->key, room}].push_back({placement.matrix().cells(), tint});
        }
    };
    for (const auto& [id, object] : scene_.objects()) {
        if (!view_.shows(object)) {
            continue;
        }
        draw(object, selected.contains(id) ? kSelectedTint : modelTint(object));
    }
    moveInto(out, std::move(models));
    moveInto(out, std::move(plants));
    if (const auto room = view_.pieceRoom()) {
        out.push_back({kPieceKey, *room, {{.tint = kSelectedTint}}, LightKind::Ground});
    }
    return out;
}

bool ScenePainter::hasMarker(const Object& object) const {
    return view_.shows(object) && !view_.showsPlants(object) && !view_.findModel(object);
}

void ScenePainter::addMarker(const Object& object, const std::array<float, 4>& tint,
                             std::vector<Instance>& out) const {
    const stagekit::Matrix shift = view_.shift(object);
    const float yaw = yawDegrees(object);
    const SceneView::Box marker = view_.boundingBox(object);
    out.push_back(shifted(box(marker.center, marker.half, tint, yaw, kWireMode), shift));
    if (!isExitArea(object) && !object.isPathPoint()) {
        const Vec3 nose =
            stagekit::Placement{{}, {0, yaw, 0}}.matrix().direction({0, 0, marker.half.z * 1.4F});
        out.push_back(shifted(box(marker.center + nose, marker.half * 0.2F, tint, yaw), shift));
    }
}

void ScenePainter::addPaths(std::vector<Instance>& out) const {
    std::map<std::tuple<std::size_t, std::string_view, std::size_t, std::size_t>, const Object*>
        points;
    for (const auto& [id, object] : scene_.objects()) {
        if (object.path && view_.shows(object)) {
            points[{object.file, object.tag, object.path->path, object.path->point}] = &object;
        }
    }
    for (const auto& [place, object] : points) {
        const auto& [file, list, path, point] = place;
        const bool last = point + 1 == object->path->pointCount;
        if (last && !object->path->closed) {
            continue;
        }
        const auto next = points.find({file, list, path, last ? 0 : point + 1});
        if (next != points.end()) {
            const Vec3& to = next->second->position;
            out.push_back(
                shifted(line(object->position, to, markerTint(*object)), view_.shift(*object)));
        }
    }
}

std::vector<Instance> ScenePainter::markers() const {
    std::vector<Instance> out;
    addPaths(out);
    for (const auto& [id, object] : scene_.objects()) {
        if (hasMarker(object)) {
            addMarker(object, markerTint(object), out);
        }
    }
    return out;
}

std::vector<Instance> ScenePainter::outline(const std::set<ObjectId>& selected) const {
    std::vector<Instance> out;
    for (const ObjectId id : selected) {
        const Object* object = scene_.find(id);
        if (object != nullptr && hasMarker(*object)) {
            addMarker(*object, kSelectedTint, out);
        }
    }
    return out;
}

}  // namespace stageforge
