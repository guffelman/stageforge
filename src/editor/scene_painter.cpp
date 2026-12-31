#include "editor/scene_painter.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>

#include "assets/paint_base.hpp"
#include "assets/piece_source.hpp"
#include "courage/game/actor_settings.hpp"
#include "courage/game/scenery_actors.hpp"
#include "courage/level/angles.hpp"
#include "courage/level/exits.hpp"
#include "courage/level/stage_light.hpp"
#include "editor/gizmo.hpp"
#include "scene/level.hpp"
#include "scene/object_kind.hpp"
#include "scene/own_look.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;
using Tint = std::array<float, 4>;

constexpr Tint kSelectedTint{1, 0.55F, 0.12F, 0.4F};
constexpr float kLineHalf = 3;
constexpr float kProbeHalf = 12;
constexpr float kProbeGain = 3;
constexpr Tint kSwingTint{0.45F, 0.62F, 0.85F, 0.8F};
constexpr Tint kHitTint{1, 0.2F, 0.12F, 1};
constexpr Tint kWireTint{1, 0.62F, 0.42F, 0.9F};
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
    {0.96F, 0.83F, 0.37F, 0.9F},
    {},
    {0.42F, 0.50F, 0.58F, 0.9F},
}};

Tint markerTint(const Object& object) {
    return kKindTints[static_cast<std::size_t>(kindOf(object))];
}

stagekit::Placement standing(const Object& object) {
    stagekit::Placement out = object.placement();
    if (!object.isActor() || (object.angle[0] == 0 && object.angle[2] == 0)) {
        return out;
    }
    const auto& settings = stagekit::ActorSettings::known();
    if (settings.uses(object.name, stagekit::ActorWord::AngleX)) {
        out.degrees.x = 0;
    }
    if (settings.uses(object.name, stagekit::ActorWord::AngleZ)) {
        out.degrees.z = 0;
    }
    return out;
}

Object posed(Object object, const SceneView::StandIn& acting) {
    object.position = acting.position;
    object.angle[1] = acting.heading;
    return object;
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

bool isBaked(const Object& object) {
    return object.isModel() && !object.isCreature() && object.use != ModelUse::Barrier;
}

template <typename Key>
using Batches = std::map<std::tuple<Key, unsigned, LightKind>, std::vector<Instance>>;

std::string keyOf(Plant plant) { return plantKey(plant); }
std::string keyOf(std::string_view model) { return std::string(model); }

Tint modelTint(const Object& object) {
    return object.use == ModelUse::Barrier ? kBarrierTint : Tint{};
}

std::array<float, 4> lookOf(const Object& object) {
    return object.isProp() ? ownLook(*object.prop) : std::array<float, 4>{};
}

LightKind lightOf(Plant plant) {
    const bool grass = plant == Plant::Grass || plant == Plant::WaterGrass;
    return grass ? LightKind::Grass : LightKind::Actor;
}

LightKind lightOf(const Object& object) {
    if (object.isProp()) {
        return LightKind::Place;
    }
    if (object.isModel()) {
        return object.isCreature() ? LightKind::Actor : LightKind::Ground;
    }
    return stagekit::isSceneryActor(object.name) ? LightKind::Scenery : LightKind::Actor;
}

void add(const PlantGroup& plants, unsigned room, const Tint& tint, Batches<Plant>& out) {
    for (const Clump& clump : plants.clumps) {
        out[{clump.plant, room, lightOf(clump.plant)}].push_back(toInstance(clump, tint));
    }
}

void add(const std::vector<stagekit::Lamp>& lamps, unsigned room, Batches<std::string_view>& out) {
    for (const stagekit::Lamp& lamp : lamps) {
        if (lamp.flame == 0) {
            continue;
        }
        const Vec3 scale{lamp.flame, lamp.flame * lamp.flameHeight, lamp.flame};
        for (const float yaw : {0.0F, 90.0F}) {
            out[{kFlameKey, room, LightKind::Ground}].push_back(
                {stagekit::Placement{lamp.position, {0, yaw, 0}, scale}.matrix().cells(), Tint{}});
        }
    }
}

void add(const SceneView::Pose& look, const InstanceGroup& group, std::vector<InstanceGroup>& out) {
    for (std::size_t index = 0; index < look.keys.size(); ++index) {
        const stagekit::LiveModel& model = look.heard->models[index];
        InstanceGroup& part = out.emplace_back(group);
        part.key = look.keys[index];
        part.bones = model.bones;
        part.visibleShapes = model.visibleShapes;
    }
}

template <typename Key>
void moveInto(std::vector<InstanceGroup>& out, Batches<Key> batches) {
    for (auto& [batch, instances] : batches) {
        const auto& [key, room, light] = batch;
        out.push_back({keyOf(key), room, std::move(instances), light});
    }
}

}  // namespace

std::vector<InstanceGroup> ScenePainter::groups(std::span<const Object* const> near,
                                                const std::set<ObjectId>& selected) const {
    if (view_.showsAsset()) {
        return {{.key = view_.showsPaint() ? kPaintKey : kAssetKey, .instances = {Instance{}}}};
    }
    Batches<std::string_view> models;
    Batches<Plant> plants;
    std::vector<InstanceGroup> out;
    const auto draw = [&](const Object& object, const Tint& tint) {
        const unsigned room = view_.lightRoom(object);
        if (view_.showsPlants(object)) {
            add(view_.plants(object), room, tint, plants);
        } else if (const SceneView::Pose* look = view_.pose(object.id);
                   look != nullptr && view_.standIn(object.id) == nullptr &&
                   !(view_.previews(object.id) && selected.contains(object.id))) {
            const stagekit::Placement place{view_.placeOf(object)};
            add(*look,
                {.room = room,
                 .instances = {{place.matrix().cells(), tint}},
                 .light = lightOf(object)},
                out);
        } else if (const auto placed = view_.findModel(object)) {
            stagekit::Placement placement = standing(object);
            placement.scale = placed->scale;
            if (!view_.showsBaked() || !isBaked(object) || selected.contains(object.id)) {
                models[{placed->key, room, lightOf(object)}].push_back(
                    {placement.matrix().cells(), tint, lookOf(object)});
            }
            add(view_.modelLamps(object), room, models);
        }
    };
    for (const Object* object : near) {
        if (!view_.shows(*object)) {
            continue;
        }
        const Tint tint = selected.contains(object->id) ? kSelectedTint : modelTint(*object);
        const SceneView::StandIn* acting = view_.standIn(object->id);
        if (acting == nullptr) {
            draw(*object, tint);
        } else if (!acting->hidden) {
            draw(posed(*object, *acting), tint);
        }
    }
    moveInto(out, std::move(models));
    moveInto(out, std::move(plants));
    if (view_.showsBaked()) {
        out.push_back({kBakedKey, 0, {Instance{}}, LightKind::Baked});
    }
    if (const auto room = view_.pieceRoom()) {
        out.push_back({kPieceKey, *room, {{.tint = kSelectedTint}}, LightKind::Ground});
    }
    return out;
}

bool ScenePainter::hasMarker(const Object& object) const {
    if (object.isProp() && !view_.showsBox(object)) {
        return false;
    }
    return view_.shows(object) && !view_.showsPlants(object) && !view_.findModel(object);
}

void ScenePainter::addLampMarker(const Object& object, const std::array<float, 4>& tint,
                                 std::vector<Instance>& out) const {
    const stagekit::Matrix shift = view_.shift(object);
    const auto& [center, half] = view_.boundingBox(object);
    const auto& [red, green, blue] = object.lamp->color;
    const Tint shine{static_cast<float>(red) / 255, static_cast<float>(green) / 255,
                     static_cast<float>(blue) / 255, kSolidMode};
    out.push_back(shifted(box(center, half * 0.5F, shine, 0), shift));
    out.push_back(shifted(box(center, half, tint, 0, kWireMode), shift));
    if (object.lamp->cone > 0) {
        const Vec3 toward = lampOf(object).direction * object.lamp->reach;
        out.push_back(shifted(line(center, center + toward, tint), shift));
    }
}

void ScenePainter::addMarker(const Object& object, const std::array<float, 4>& tint,
                             std::vector<Instance>& out) const {
    const stagekit::Matrix shift = view_.shift(object);
    if (object.lamp) {
        addLampMarker(object, tint, out);
        return;
    }
    if (object.isProp()) {
        const auto [center, half] = view_.propBox(object);
        const stagekit::Matrix place = object.placement().matrix();
        out.push_back(shifted(box(center, half, tint, 0, kWireMode), shift * place));
        return;
    }
    const float yaw = yawDegrees(object);
    const SceneView::Box marker = view_.boundingBox(object);
    out.push_back(shifted(box(marker.center, marker.half, tint, yaw, kWireMode), shift));
    if (!isExitArea(object) && !object.isPathPoint()) {
        const Vec3 nose =
            stagekit::Placement{{}, {0, yaw, 0}}.matrix().direction({0, 0, marker.half.z * 1.4F});
        out.push_back(shifted(box(marker.center + nose, marker.half * 0.2F, tint, yaw), shift));
    }
}

void ScenePainter::addPaths(std::span<const Object* const> near, std::vector<Instance>& out) const {
    std::map<std::tuple<std::size_t, std::string_view, std::size_t, std::size_t>, const Object*>
        points;
    for (const Object* object : near) {
        if (object->path && view_.shows(*object)) {
            points[{object->file, object->tag, object->path->path, object->path->point}] = object;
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

void ScenePainter::addTrail(std::vector<Instance>& out) const {
    const auto& [id, lines] = view_.trail();
    const Object* const object = scene_.find(id);
    if (object == nullptr || !view_.shows(*object)) {
        return;
    }
    const stagekit::Matrix shift = view_.shift(*object);
    for (const auto& [from, to, isHit] : lines) {
        out.push_back(shifted(line(from, to, isHit ? kHitTint : kSwingTint), shift));
    }
}

void ScenePainter::addProbes(std::vector<Instance>& out) const {
    if (!view_.showsProbes()) {
        return;
    }
    const auto shown = [](float value) { return std::min(value * kProbeGain, 1.0F); };
    for (const auto& [position, light, lamps] : view_.probes().probes) {
        const Tint tint{shown(light.x), shown(light.y), shown(light.z), kSolidMode};
        out.push_back(box(position, {kProbeHalf, kProbeHalf, kProbeHalf}, tint));
    }
}

std::vector<Instance> ScenePainter::markers(std::span<const Object* const> near) const {
    std::vector<Instance> out;
    addPaths(near, out);
    addTrail(out);
    addProbes(out);
    for (const Object* object : near) {
        if (hasMarker(*object)) {
            addMarker(*object, markerTint(*object), out);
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

std::vector<Instance> ScenePainter::wires(const std::vector<SwitchLink>& links,
                                          const std::set<ObjectId>& selected) const {
    const auto centerOf = [&](const Object& object) {
        return view_.shift(object).point(view_.boundingBox(object).center);
    };
    std::vector<Instance> out;
    for (const auto& [sourceId, targetId] : links) {
        const Object* source = scene_.find(sourceId);
        const Object* target = scene_.find(targetId);
        const bool isChosen = selected.contains(sourceId) || selected.contains(targetId);
        if (isChosen && view_.shows(*source) && view_.shows(*target)) {
            out.push_back(line(centerOf(*source), centerOf(*target), kWireTint));
        }
    }
    return out;
}

}  // namespace stageforge
