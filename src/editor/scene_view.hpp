#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "assets/actor_models.hpp"
#include "assets/stage_preview.hpp"
#include "scene/level.hpp"
#include "scene/lighting.hpp"
#include "scene/plant_cache.hpp"
#include "scene/rooms.hpp"
#include "stagekit/link/live_game.hpp"

namespace stageforge {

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
    };
    struct Trail {
        ObjectId id = 0;
        std::vector<TrailLine> lines;
    };

    struct StandIn {
        stagekit::Vec3 position;
        std::int16_t heading = 0;
        bool hidden = false;
    };

    SceneView(const Scene& scene, const ActorModels& actorModels)
        : scene_(scene), actorModels_(actorModels) {}

    void reset();
    void addRoom(RoomData room);
    void addActor(const ActorData& actor);
    void addModel(const std::shared_ptr<const ModelPreview>& model);
    void setCustomStage(const level::CustomStage& stage, const StagePreview& preview);
    void setAdded(const AddedPreview& added);
    void setRoom(std::optional<unsigned> room) { rooms_.show(room); }
    void placeRooms();
    stagekit::Matrix enter(std::optional<unsigned> room) { return rooms_.enter(room); }
    void setLayer(std::optional<unsigned> layer);
    void showSolids(bool on) { solids_ = on; }
    void showPaths(bool on) { paths_ = on; }
    void showProbes(bool on) { showsProbes_ = on; }
    void setProbes(stagekit::ProbeGrid probes) { probes_ = std::move(probes); }
    void hide(std::set<ObjectId> objects);
    void setPose(ObjectId id, Pose pose) { poses_[id] = std::move(pose); }
    void stopPose(ObjectId id) { poses_.erase(id); }
    void setTrail(Trail trail) { trail_ = std::move(trail); }
    void clearPoses() {
        poses_.clear();
        previewed_.reset();
    }
    void setFlags(std::optional<stagekit::LiveFlags> flags) { flags_ = std::move(flags); }
    void preview(std::optional<ObjectId> id) { previewed_ = id; }
    void setStandIns(std::map<ObjectId, StandIn> standIns) { standIns_ = std::move(standIns); }
    void showPiece(std::optional<unsigned> room) { pieceRoom_ = room; }
    void showBaked(bool on) { baked_ = on; }
    void showAsset(bool on) { asset_ = on; }

    [[nodiscard]] const Rooms& rooms() const { return rooms_; }
    [[nodiscard]] bool showsAsset() const { return asset_; }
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
    [[nodiscard]] bool hasModel(const std::string& key) const { return models_.contains(key); }
    [[nodiscard]] const std::set<ObjectId>& hidden() const { return hidden_; }
    [[nodiscard]] bool showsBaked() const { return baked_ && hasModel(kBakedKey); }
    [[nodiscard]] bool solids() const { return solids_; }
    [[nodiscard]] bool showsProbes() const { return showsProbes_; }
    [[nodiscard]] const stagekit::ProbeGrid& probes() const { return probes_; }
    [[nodiscard]] bool paths() const { return paths_; }
    [[nodiscard]] const Lighting& lighting() const;
    [[nodiscard]] std::optional<unsigned> roomOf(const Object& object) const;
    [[nodiscard]] stagekit::Matrix shift(const Object& object) const {
        return rooms_.shift(roomOf(object));
    }
    [[nodiscard]] const stagekit::Bounds* roomBounds(unsigned room) const;
    [[nodiscard]] bool shows(const Object& object) const;
    [[nodiscard]] bool hasPlace(const Object& object) const;
    [[nodiscard]] unsigned revision() const { return revision_; }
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
    void findExitFloors(unsigned room, const stagekit::Collision& collision);
    [[nodiscard]] std::vector<stagekit::Lamp> lamps() const;
    [[nodiscard]] std::optional<Box> areaBox(const Object& object) const;

    const Scene& scene_;
    const ActorModels& actorModels_;
    std::map<unsigned, Collision> collision_;
    std::map<std::pair<unsigned, unsigned>, stagekit::Bounds> exitFloors_;
    std::map<std::string, Model> models_;
    mutable PlantCache plants_;
    Rooms rooms_;
    std::set<ObjectId> hidden_;
    std::map<ObjectId, Pose> poses_;
    Trail trail_;
    std::map<ObjectId, StandIn> standIns_;
    std::optional<ObjectId> previewed_;
    std::optional<stagekit::LiveFlags> flags_;
    std::optional<unsigned> layer_ = 0;
    bool solids_ = false;
    bool showsProbes_ = false;
    stagekit::ProbeGrid probes_;
    bool paths_ = false;
    bool asset_ = false;
    bool baked_ = false;
    std::optional<unsigned> pieceRoom_;
    unsigned revision_ = 0;
    mutable std::shared_ptr<const StageLight> light_;
    mutable Lighting lighting_;
};

}  // namespace stageforge
