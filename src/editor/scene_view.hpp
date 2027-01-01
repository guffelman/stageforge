#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "assets/actor_models.hpp"
#include "assets/stage_preview.hpp"
#include "scene/camera.hpp"
#include "scene/level.hpp"
#include "scene/lighting.hpp"
#include "scene/place.hpp"
#include "scene/place_light.hpp"
#include "scene/plant_cache.hpp"
#include "scene/rooms.hpp"
#include "scene/view_quality.hpp"
#include "stagekit/link/live_game.hpp"
#include "world/world_stream.hpp"

namespace stageforge {

inline constexpr float kLeastSight = 1;
inline constexpr float kUsualSight = 4;
inline constexpr float kMostSight = 20;
inline constexpr std::string_view kPlayerName = "live player";

class SceneView {
public:
    struct Box {
        stagekit::Vec3 center;
        stagekit::Vec3 half;
    };
    struct Collision {
        stagekit::Collision mesh;
        stagekit::Bounds bounds;
    };
    struct Model {
        stagekit::Bounds bounds;
        float scale = 1;
        std::shared_ptr<const ModelPreview> custom;
        std::shared_ptr<const SolidShape> shape;
    };
    struct PlacedModel {
        std::string_view key;
        const Model* model = nullptr;
        stagekit::Vec3 scale;
    };

    struct Pose {
        std::shared_ptr<const stagekit::LivePose> heard;
        std::vector<std::string> keys;
    };

    struct TrailLine {
        stagekit::Vec3 from;
        stagekit::Vec3 to;
        bool isHit = false;
        bool operator==(const TrailLine&) const = default;
    };
    struct Trail {
        ObjectId id = 0;
        std::vector<TrailLine> lines;
        bool operator==(const Trail&) const = default;
    };

    struct StandIn {
        stagekit::Vec3 position;
        std::int16_t heading = 0;
        bool hidden = false;
        bool operator==(const StandIn&) const = default;
    };

    SceneView(const Scene& scene, const ActorModels& actorModels, WorldStream* world = nullptr)
        : scene_(scene), actorModels_(actorModels), world_(world) {}

    void reset();
    void addRoom(RoomData room);
    void addActor(const ActorData& actor);
    void removeActor(const std::string& key) {
        models_.erase(key);
        ++looks_;
    }
    void addModel(const std::shared_ptr<const ModelPreview>& model);
    void setCustomStage(const level::CustomStage& stage, const StagePreview& preview);
    void setAdded(const AddedPreview& added);
    void setRoom(std::optional<unsigned> room) {
        if (room != rooms_.current()) {
            ++looks_;
        }
        rooms_.show(room);
    }
    void placeRooms();
    stagekit::Matrix enter(std::optional<unsigned> room);
    void setLayer(std::optional<unsigned> layer);
    void setPlace(std::shared_ptr<const OpenPlace> place, const stagekit::Daylight& day);
    void setEye(const stagekit::Vec3& eye) { eye_ = eye; }
    void showMissing(bool on) { change(showsMissing_, on); }
    void setSight(float sight) { change(hasWorld() ? worldSight_ : sight_, sight); }
    void setWeather(std::size_t weather) { change(weather_, weather); }
    void setShadowReach(float reach) { change(shadowReach_, reach); }
    void showSolids(bool on) { change(solids_, on); }
    void showPaths(bool on) { change(paths_, on); }
    void showProbes(bool on) { change(showsProbes_, on); }
    void setProbes(stagekit::ProbeGrid probes) {
        probes_ = std::move(probes);
        ++looks_;
    }
    void hide(std::set<ObjectId> objects);
    void setPose(ObjectId id, Pose pose) {
        poses_[id] = std::move(pose);
        ++looks_;
    }
    void stopPose(ObjectId id) { looks_ += static_cast<unsigned>(poses_.erase(id)); }
    void setTrail(Trail trail) { change(trail_, std::move(trail)); }
    void clearPoses() {
        poses_.clear();
        previewed_.reset();
        ++looks_;
    }
    void setFlags(std::optional<stagekit::LiveFlags> flags) { change(flags_, std::move(flags)); }
    void preview(std::optional<ObjectId> id) { change(previewed_, id); }
    void setStandIns(std::map<ObjectId, StandIn> standIns) {
        change(standIns_, std::move(standIns));
    }
    void showPiece(std::optional<unsigned> room) { change(pieceRoom_, room); }
    void showBaked(bool on) { change(baked_, on); }
    void showAsset(bool on) { change(asset_, on); }
    void showPaint(bool on) { change(paint_, on); }

    [[nodiscard]] const Rooms& rooms() const { return rooms_; }
    [[nodiscard]] bool showsAsset() const { return asset_; }
    [[nodiscard]] bool showsPaint() const { return paint_; }
    [[nodiscard]] std::vector<GameFile> modelFiles(const Object& object) const;
    [[nodiscard]] std::set<std::string> ownMaterials(const Object& object) const;
    [[nodiscard]] std::set<unsigned> shownRooms() const {
        return asset_ ? std::set<unsigned>() : rooms_.shown();
    }
    [[nodiscard]] std::optional<unsigned> layer() const { return layer_; }
    [[nodiscard]] const Trail& trail() const { return trail_; }
    [[nodiscard]] const Pose* pose(ObjectId id) const;
    [[nodiscard]] stagekit::Vec3 placeOf(const Object& object) const;
    [[nodiscard]] const StandIn* standIn(ObjectId id) const;
    [[nodiscard]] bool previews(ObjectId id) const { return previewed_ == id; }
    [[nodiscard]] std::string modelProblem(const Object& object) const;
    [[nodiscard]] bool hasModel(const std::string& key) const { return models_.contains(key); }
    [[nodiscard]] const std::set<ObjectId>& hidden() const { return hidden_; }
    [[nodiscard]] bool showsBaked() const { return baked_ && hasModel(kBakedKey); }
    [[nodiscard]] bool solids() const { return solids_; }
    [[nodiscard]] bool showsProbes() const { return showsProbes_; }
    [[nodiscard]] const stagekit::ProbeGrid& probes() const { return probes_; }
    [[nodiscard]] bool paths() const { return paths_; }
    [[nodiscard]] std::vector<const Object*> near(const CameraView& camera) const;
    [[nodiscard]] std::size_t weather() const { return weather_; }
    [[nodiscard]] std::optional<PlaceLight> placeLight(std::span<const Object* const> near,
                                                       float hour) const;
    [[nodiscard]] const Lighting& lighting(std::span<const Object* const> near) const;
    [[nodiscard]] std::optional<unsigned> roomOf(const Object& object) const;
    [[nodiscard]] stagekit::Matrix shift(const Object& object) const {
        return rooms_.shift(roomOf(object));
    }
    [[nodiscard]] const stagekit::Bounds* roomBounds(unsigned room) const;
    [[nodiscard]] bool shows(const Object& object) const;
    [[nodiscard]] float sight() const { return hasWorld() ? worldSight_ : sight_; }
    [[nodiscard]] bool hasWorld() const { return world_ != nullptr && world_->isOpen(); }
    [[nodiscard]] bool showsMissing() const { return showsMissing_; }
    [[nodiscard]] bool showsBox(const Object& prop) const {
        return !prop.isStockProp() || (showsMissing_ && prop.prop->nearest == 0);
    }
    [[nodiscard]] Box propBox(const Object& prop) const { return boxOf(modelOf(prop)); }
    [[nodiscard]] Box boxOf(const ModelName& model) const;
    [[nodiscard]] bool hasPlace(const Object& object) const;
    [[nodiscard]] bool isArea(const Object& object) const;
    [[nodiscard]] unsigned revision() const { return revision_; }
    [[nodiscard]] unsigned looks() const { return looks_ + revision_; }
    [[nodiscard]] Box boundingBox(const Object& object) const;
    [[nodiscard]] stagekit::Bounds boundsOf(const std::vector<const Object*>& objects) const;
    [[nodiscard]] const std::map<unsigned, Collision>& collision() const { return collision_; }
    [[nodiscard]] std::optional<PlacedModel> findModel(const Object& object) const;
    [[nodiscard]] std::vector<stagekit::Lamp> modelLamps(const Object& object) const;
    [[nodiscard]] bool isSwitchOn(unsigned number) const {
        return flags_ && flags_->isSwitchOn(number);
    }
    [[nodiscard]] bool burns(const Object& object) const;
    [[nodiscard]] bool showsPlants(const Object& object) const;
    [[nodiscard]] const PlantGroup& plants(const Object& object) const;
    [[nodiscard]] unsigned lightRoom(const Object& object) const;
    [[nodiscard]] std::optional<unsigned> pieceRoom() const { return pieceRoom_; }

private:
    template <typename T>
    void change(T& held, T value) {
        if (held != value) {
            held = std::move(value);
            ++looks_;
        }
    }
    void findExitFloors(unsigned room, const stagekit::Collision& collision);
    [[nodiscard]] std::vector<stagekit::Lamp> lamps(std::span<const Object* const> near) const;
    [[nodiscard]] Lighting stageLighting() const;
    [[nodiscard]] const std::vector<stagekit::PlaceLamp>* propLamps(const ModelName& model) const;
    [[nodiscard]] const stagekit::Bounds* sizeOf(const ModelName& model) const;
    [[nodiscard]] bool isInSight(const Object& prop) const;
    [[nodiscard]] float reachOf(const Object& prop) const;
    [[nodiscard]] bool castsIntoView(const Object& prop) const;
    [[nodiscard]] bool isInView(const Object& prop, const CameraView& camera) const;
    [[nodiscard]] std::optional<Box> areaBox(const Object& object) const;

    const Scene& scene_;
    const ActorModels& actorModels_;
    WorldStream* world_;
    std::map<unsigned, Collision> collision_;
    std::map<std::pair<unsigned, unsigned>, stagekit::Bounds> exitFloors_;
    std::unordered_map<std::string, Model> models_;
    mutable PlantCache plants_;
    Rooms rooms_;
    std::set<ObjectId> hidden_;
    std::map<ObjectId, Pose> poses_;
    Trail trail_;
    std::map<ObjectId, StandIn> standIns_;
    std::optional<ObjectId> previewed_;
    std::optional<stagekit::LiveFlags> flags_;
    std::optional<unsigned> layer_ = 0;
    std::shared_ptr<const OpenPlace> place_;
    stagekit::Daylight day_;
    stagekit::Vec3 eye_;
    float sight_ = kUsualSight;
    float worldSight_ = kWorldSight;
    float shadowReach_ = stepOf(kUsualQuality).shadowReach;
    std::size_t weather_ = 0;
    bool showsMissing_ = false;
    bool solids_ = false;
    bool showsProbes_ = false;
    stagekit::ProbeGrid probes_;
    bool paths_ = false;
    bool asset_ = false;
    bool paint_ = false;
    bool baked_ = false;
    std::optional<unsigned> pieceRoom_;
    unsigned revision_ = 0;
    unsigned looks_ = 0;
    mutable std::shared_ptr<const StageLight> light_;
    mutable Lighting lighting_;
};

}  // namespace stageforge
