#pragma once

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "assets/actor_models.hpp"
#include "assets/custom_stage.hpp"
#include "render/instance.hpp"
#include "scene/camera.hpp"
#include "scene/lighting.hpp"
#include "scene/plant_cache.hpp"
#include "scene/rooms.hpp"

namespace stageforge {

[[nodiscard]] float yawDegrees(const Object& object);

class SceneView {
public:
    struct Box {
        stagekit::Vec3 center;
        stagekit::Vec3 half;
    };
    struct Hit {
        float distance = 0;
        unsigned room = 0;
        std::optional<ObjectId> model;
    };

    SceneView(const Scene& scene, const ActorModels& actorModels)
        : scene_(scene), actorModels_(actorModels) {}

    void reset();
    void addRoom(RoomData room);
    void addActor(const ActorData& actor);
    void setCustomStage(const CustomStage& stage);
    void setRoom(std::optional<unsigned> room) { rooms_.show(room); }
    void setLayer(std::optional<unsigned> layer);

    [[nodiscard]] const Rooms& rooms() const { return rooms_; }
    [[nodiscard]] std::optional<unsigned> layer() const { return layer_; }
    [[nodiscard]] const Lighting& lighting() const { return lighting_; }
    [[nodiscard]] std::optional<unsigned> roomOf(const Object& object) const;
    [[nodiscard]] const stagekit::Bounds* roomBounds(unsigned room) const;
    [[nodiscard]] bool shows(const Object& object) const;
    [[nodiscard]] Box boundingBox(const Object& object) const;

    [[nodiscard]] std::optional<Hit> ground(const Ray& ray,
                                            std::optional<ObjectId> skipped = {}) const;
    [[nodiscard]] std::optional<ObjectId> pick(const Ray& ray) const;
    [[nodiscard]] std::vector<InstanceGroup> groups(std::optional<ObjectId> selected) const;
    [[nodiscard]] std::vector<Instance> markers(std::optional<ObjectId> selected) const;

private:
    struct Collision {
        std::vector<stagekit::Triangle> triangles;
        stagekit::Bounds bounds;
    };
    struct Model {
        stagekit::Bounds bounds;
        float scale = 1;
        std::shared_ptr<const CustomModel> custom;
    };
    struct PlacedModel {
        std::string_view key;
        const Model* model = nullptr;
        stagekit::Vec3 scale;
    };

    [[nodiscard]] std::optional<PlacedModel> findModel(const Object& object) const;
    [[nodiscard]] bool showsPlants(const Object& object) const;
    [[nodiscard]] const PlantGroup& plants(const Object& object) const;
    [[nodiscard]] unsigned lightRoom(const Object& object) const;

    const Scene& scene_;
    const ActorModels& actorModels_;
    std::map<unsigned, Collision> collision_;
    std::map<std::string, Model> models_;
    mutable PlantCache plants_;
    Rooms rooms_;
    std::optional<unsigned> layer_ = 0;
    Lighting lighting_;
};

}  // namespace stageforge
