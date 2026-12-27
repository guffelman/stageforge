#include "editor/scene_view.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "courage/level/angles.hpp"
#include "courage/level/exits.hpp"
#include "courage/level/stage_light.hpp"
#include "scene/level.hpp"
#include "stagekit/formats/material_effect.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kMarkerHalf = 35;
constexpr float kHiddenMarkerHalf = 18;
constexpr float kPointHalf = 14;
constexpr float kMinHalf = 8;

constexpr float kBoxExitHalf = 75;
constexpr float kHoleExitRadius = 100;
}  // namespace

void SceneView::reset() {
    collision_.clear();
    exitFloors_.clear();
    models_.clear();
    plants_ = {};
    pieceRoom_.reset();
    asset_ = false;
    baked_ = false;
    probes_ = {};
    hidden_.clear();
    standIns_.clear();
    clearPoses();
    rooms_ = Rooms(scene_);
    setLayer(scene_.firstLayer());
}

void SceneView::addRoom(RoomData room) {
    plants_.setGround(room.room, room.collision.triangles);
    findExitFloors(room.room, room.collision);
    collision_[room.room] = {std::move(room.collision), room.mesh.bounds};
}

void SceneView::placeRooms() {
    RoomGround ground;
    for (const auto& [room, collision] : collision_) {
        ground[room] = &collision.mesh;
    }
    rooms_.place(scene_, ground);
}

void SceneView::addActor(const ActorData& actor) {
    models_[actor.key] = {actor.bounds, actor.scale, nullptr};
}

void SceneView::addModel(const std::shared_ptr<const ModelPreview>& model) {
    models_[model->data.key] = {model->data.bounds, 1, model};
}

void SceneView::setCustomStage(const level::CustomStage& stage, const StagePreview& preview) {
    for (const auto& [key, model] : preview.models) {
        addModel(model);
    }
    plants_.setGround(0, stage.collision().triangles);
    findExitFloors(0, stage.collision());
}

void SceneView::setAdded(const AddedPreview& added) {
    for (const auto& [key, model] : added.models) {
        addModel(model);
    }
    ++revision_;
}

void SceneView::findExitFloors(unsigned room, const stagekit::Collision& collision) {
    std::erase_if(exitFloors_, [&](const auto& entry) { return entry.first.first == room; });
    for (const stagekit::Triangle& triangle : collision.triangles) {
        const unsigned exit = collision.surfaces.rows.at(triangle.surface).exit();
        if (exit == stagekit::kNoExit) {
            continue;
        }
        for (const Vec3& corner : triangle.corners) {
            exitFloors_[{room, exit}].add(corner);
        }
    }
    ++revision_;
}

void SceneView::setLayer(std::optional<unsigned> layer) {
    layer_ = layer;
    light_.reset();
    lighting_ = Lighting(scene_, layer.value_or(0));
}

const Lighting& SceneView::lighting() const {
    const Object* object = findLight(scene_);
    const auto light = object != nullptr ? object->light : nullptr;
    if (light != light_) {
        light_ = light;
        lighting_ = light ? Lighting(light->day) : Lighting(scene_, layer_.value_or(0));
    }
    const stagekit::LiveLight live = light ? light->live() : stagekit::LiveLight{};
    lighting_.setLamps(lamps(), {.actors = live.lamps, .ground = 1, .live = live});
    return lighting_;
}

std::vector<stagekit::Lamp> SceneView::lamps() const {
    std::vector<stagekit::Lamp> out;
    for (const Object& object : std::views::values(scene_.objects())) {
        if (hidden_.contains(object.id)) {
            continue;
        }
        if (object.lamp) {
            out.push_back(lampOf(object));
            continue;
        }
        std::ranges::copy(modelLamps(object), std::back_inserter(out));
    }
    return out;
}

std::vector<stagekit::Lamp> SceneView::modelLamps(const Object& object) const {
    const auto placed = object.isModel() ? findModel(object) : std::nullopt;
    if (!placed || !placed->model->custom) {
        return {};
    }
    return lampsOf(*placed->model->custom->source, object);
}

bool SceneView::burns(const Object& object) const {
    return std::ranges::any_of(modelLamps(object),
                               [](const stagekit::Lamp& lamp) { return lamp.flame > 0; });
}

std::optional<unsigned> SceneView::roomOf(const Object& object) const {
    return scene_.files()[object.file].room;
}

const stagekit::Bounds* SceneView::roomBounds(unsigned room) const {
    const auto found = collision_.find(room);
    return found != collision_.end() ? &found->second.bounds : nullptr;
}

bool SceneView::shows(const Object& object) const {
    const auto layer = level::layerOf(object.tag);
    return !asset_ && !hidden_.contains(object.id) && (!layer || !layer_ || layer == layer_) &&
           rooms_.shows(roomOf(object)) && hasPlace(object) && (paths_ || !object.isPathPoint());
}

void SceneView::hide(std::set<ObjectId> objects) {
    if (objects != hidden_) {
        hidden_ = std::move(objects);
        ++revision_;
    }
}

bool SceneView::hasPlace(const Object& object) const {
    return !object.isFixed() || areaBox(object);
}

std::optional<SceneView::Box> SceneView::areaBox(const Object& object) const {
    if (object.isExitRow()) {
        const auto found = exitFloors_.find({roomOf(object).value_or(0), *object.slot});
        if (!roomOf(object) || found == exitFloors_.end()) {
            return std::nullopt;
        }
        const Vec3 half = found->second.size() * 0.5F;
        return Box{found->second.center(),
                   {std::fmax(half.x, kMinHalf), std::fmax(half.y, kMinHalf),
                    std::fmax(half.z, kMinHalf)}};
    }
    if (isExitBox(object)) {
        const Vec3 half = object.scale * kBoxExitHalf;
        return Box{object.position + Vec3{0, half.y, 0}, half};
    }
    if (isExitHole(object)) {
        const float radius = object.scale.x * kHoleExitRadius;
        return Box{object.position + Vec3{0, kMarkerHalf, 0}, {radius, kMarkerHalf, radius}};
    }
    return std::nullopt;
}

std::optional<SceneView::PlacedModel> SceneView::findModel(const Object& object) const {
    if (object.isModel()) {
        const auto found = models_.find(modelKey(object));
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

std::vector<GameFile> SceneView::modelFiles(const Object& object) const {
    return object.isModel() ? std::vector<GameFile>{} : actorModels_.files(object, scene_.stage());
}

std::set<std::string> SceneView::ownMaterials(const Object& object) const {
    std::set<std::string> out;
    const auto placed = object.isModel() ? findModel(object) : std::nullopt;
    if (!placed || !placed->model->custom) {
        return out;
    }
    for (const stagekit::SceneObject& part : placed->model->custom->source->scene.objects) {
        for (const stagekit::Mesh& mesh : part.model.meshes) {
            const stagekit::Material& material = part.model.materials.at(mesh.material);
            if (takesEffect(material)) {
                out.insert(material.name);
            }
        }
    }
    return out;
}

const SceneView::StandIn* SceneView::standIn(ObjectId id) const {
    const auto found = standIns_.find(id);
    return found != standIns_.end() ? &found->second : nullptr;
}

const SceneView::Pose* SceneView::pose(ObjectId id) const {
    const auto found = poses_.find(id);
    const bool ready =
        found != poses_.end() &&
        std::ranges::any_of(found->second.keys, [&](const auto& key) { return hasModel(key); });
    return ready ? &found->second : nullptr;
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

Vec3 SceneView::placeOf(const Object& object) const {
    const Pose* const look = object.isCreature() ? pose(object.id) : nullptr;
    return look != nullptr ? look->heard->models.front().origin : object.position;
}

SceneView::Box SceneView::boundingBox(const Object& object) const {
    if (const auto area = areaBox(object)) {
        return *area;
    }
    if (object.isPathPoint() || object.isLamp()) {
        return {object.position, {kPointHalf, kPointHalf, kPointHalf}};
    }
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
    return {placeOf(object) + turn.matrix().direction(bounds.center()),
            {std::fmax(half.x * scale.x, kMinHalf), std::fmax(half.y * scale.y, kMinHalf),
             std::fmax(half.z * scale.z, kMinHalf)}};
}

stagekit::Bounds SceneView::boundsOf(const std::vector<const Object*>& objects) const {
    stagekit::Bounds out;
    for (const Object* object : objects) {
        const auto [place, half] = boundingBox(*object);
        const stagekit::Vec3 center = shift(*object).point(place);
        out.merge({center - half, center + half});
    }
    return out;
}

}  // namespace stageforge
