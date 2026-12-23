#include "editor/scene_painter.hpp"

#include <map>
#include <string>
#include <string_view>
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
}};

Tint markerTint(const Object& object) {
    return kKindTints[static_cast<std::size_t>(kindOf(object))];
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

template <typename Key>
void moveInto(std::vector<InstanceGroup>& out, Batches<Key> batches) {
    for (auto& [batch, instances] : batches) {
        const auto& [key, room] = batch;
        out.push_back({keyOf(key), room, std::move(instances), lightOf(key)});
    }
}

}  // namespace

std::vector<InstanceGroup> ScenePainter::groups(const std::set<ObjectId>& selected) const {
    Batches<std::string_view> models;
    Batches<Plant> plants;
    for (const auto& [id, object] : scene_.objects()) {
        if (!view_.shows(object)) {
            continue;
        }
        const Tint tint = selected.contains(id) ? kSelectedTint : modelTint(object);
        const unsigned room = view_.lightRoom(object);
        if (view_.showsPlants(object)) {
            add(view_.plants(object), room, tint, plants);
        } else if (const auto placed = view_.findModel(object)) {
            stagekit::Placement placement = object.placement();
            placement.scale = placed->scale;
            models[{placed->key, room}].push_back({placement.matrix().cells(), tint});
        }
    }
    std::vector<InstanceGroup> out;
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
    const float yaw = yawDegrees(object);
    const SceneView::Box marker = view_.boundingBox(object);
    out.push_back(box(marker.center, marker.half, tint, yaw, kWireMode));
    if (!isExitArea(object)) {
        const Vec3 nose =
            stagekit::Placement{{}, {0, yaw, 0}}.matrix().direction({0, 0, marker.half.z * 1.4F});
        out.push_back(box(marker.center + nose, marker.half * 0.2F, tint, yaw));
    }
}

std::vector<Instance> ScenePainter::markers() const {
    std::vector<Instance> out;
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
