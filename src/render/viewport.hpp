#pragma once

#include <array>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <vector>

#include "assets/actor_models.hpp"
#include "render/effect_layer.hpp"
#include "render/frame.hpp"
#include "render/game_order.hpp"
#include "render/material_effects.hpp"
#include "render/mesh.hpp"
#include "render/picture_compose.hpp"
#include "render/picture_finish.hpp"
#include "render/place_layer.hpp"
#include "render/sky.hpp"
#include "scene/camera.hpp"
#include "scene/instance.hpp"
#include "scene/lighting.hpp"
#include "scene/plant_draw.hpp"
#include "scene/view_quality.hpp"

namespace stageforge {

struct View {
    CameraView camera;
    Area area;
    const Lighting* lighting = nullptr;
    std::optional<PlaceLight> place;
    WaterView water;
    float hour = kNoon;
    float seconds = 0;
    std::span<const InstanceGroup> groups;
    std::span<const PlantDraw> plants;
    std::span<const Instance> markers;
    std::span<const Instance> ghosts;
    std::span<const Instance> handles;
    std::span<const EffectInstance> effects;
    std::set<unsigned> rooms;
    std::function<stagekit::Matrix(unsigned)> shift;
    std::optional<unsigned> mainRoom;
    bool solids = false;
    bool outside = true;
    QualityStep quality = stepOf(kUsualQuality);
    int scale = 100;
    unsigned still = 0;
};

class Viewport {
public:
    explicit Viewport(stratus::Device& device);

    void addRoom(unsigned room, const MeshData& data) {
        rooms_.erase(room);
        rooms_.try_emplace(room, pictures_, data);
        ++revision_;
    }
    void addSolid(unsigned room, const MeshData& data) {
        solids_.erase(room);
        solids_.try_emplace(room, pictures_, data);
        ++revision_;
    }
    void clearAddedSolids() {
        addedSolids_.clear();
        ++revision_;
    }
    void addAddedSolid(unsigned room, const MeshData& data) {
        addedSolids_.try_emplace(room, pictures_, data);
        ++revision_;
    }
    void addActor(const ActorData& data);
    void setPicture(const PictureRead& read) {
        pictures_.set(read);
        ++revision_;
    }
    void removeActor(const std::string& key);
    void addPlants(const PlantBlock& block);
    void removePlants(std::uint32_t region) {
        plants_.erase(region);
        ++revision_;
    }
    void setAnimation(const std::string& key, const stagekit::JointAnimation& animation);
    void setSky(const SkyData& data) {
        sky_.emplace(pictures_, data);
        ++revision_;
    }
    void clearSky() {
        sky_.reset();
        ++revision_;
    }
    [[nodiscard]] MaterialEffects& materialEffects() { return materialEffects_; }
    void clear();
    [[nodiscard]] unsigned revision() const { return revision_ + materialEffects_.revision(); }
    [[nodiscard]] bool animated() const;
    [[nodiscard]] bool isSettled() const { return !finishes_ || finish_.isSettled(); }
    void draw(const Frame& frame, View view);

private:
    struct Targets {
        GpuTexture color;
        GpuTexture depth;
        GpuTexture marks;
        std::uint32_t width = 0;
        std::uint32_t height = 0;
        std::uint32_t samples = 0;
    };
    struct Actor {
        ActorData data;
        std::vector<Mesh> meshes;
        std::vector<std::vector<stagekit::Matrix>> pose;
        std::vector<std::vector<stagekit::Vec3>> joints;
        std::optional<std::size_t> firstBody;
    };
    struct Draw {
        const Mesh* mesh = nullptr;
        const LightState* light = nullptr;
        std::optional<unsigned> room;
        std::uint32_t firstBone = 0;
        std::uint64_t visibleShapes = kAllShapes;
        bool skinned = false;
        bool actor = false;
        std::uint32_t firstInstance = 0;
        std::uint32_t instanceCount = 1;
        bool isOrdered = false;
    };

    [[nodiscard]] stratus::PipelineHandle pipeline(const Batch& batch, std::uint32_t samples);
    [[nodiscard]] const RoomLight& roomLight(unsigned room) const;
    void markMoving(const std::string& key);
    void resize(Targets& targets, std::uint32_t width, std::uint32_t height, std::uint32_t samples,
                bool isPassing);
    [[nodiscard]] const LightState& groupLight(const InstanceGroup& group) const;
    [[nodiscard]] const RoomLight& mainLight(const View& view) const;
    void updateLights(const View& view);
    void updatePoses(const Frame& frame, const View& view);
    void buildDraws(const Frame& frame, const View& view, bool isSmall);
    void addSky(const Frame& frame, const View& view, std::vector<Instance>& instances);
    void addRooms(const View& view, GameOrder& order);
    void addSolids(const View& view, std::vector<Instance>& instances);
    [[nodiscard]] PropDraws addGroups(const View& view, std::vector<Instance>& instances,
                                      GameOrder& order);
    [[nodiscard]] std::vector<PlantLot> plantLots(stratus::CommandList& commands,
                                                  const View& view) const;
    [[nodiscard]] Draw addBoxes(const Mesh& mesh, std::span<const Instance> boxes,
                                std::vector<Instance>& instances) const;
    void bind(stratus::CommandList& commands, const Draw& draw);
    void writeCameras(stratus::CommandList& commands, const View& view, const CameraView& camera);
    void keepMarks(Targets& targets) const;
    [[nodiscard]] Float4 backColor(const View& view) const;
    void bindLight(stratus::CommandList& commands, const LightState& light);
    void bindTextures(stratus::CommandList& commands, const Mesh& mesh, const Batch& batch) const;
    void drawMesh(stratus::CommandList& commands, const Draw& draw, bool translucent,
                  std::uint32_t samples);
    void drawBatch(stratus::CommandList& commands, const Draw& draw, const Batch& batch,
                   std::uint32_t samples, std::uint32_t firstInstance, std::uint32_t instanceCount);
    void drawLater(stratus::CommandList& commands, std::uint32_t samples);
    void beginPass(const Frame& frame, const View& view, const stratus::RenderPassDesc& pass);
    void drawOpen(const Frame& frame, const View& view);
    void drawScene(const Frame& frame, const View& view);
    void drawInside(const Frame& frame, const View& view);
    [[nodiscard]] PictureCompose::Marks drawMarks(const Frame& frame, const Frame& scene,
                                                  const View& view, const Area& area);
    void drawMarkers(stratus::CommandList& commands, std::uint32_t samples);
    void setView(stratus::CommandList& commands, const CameraView& camera, const Area& area);

    stratus::Device& device_;
    Pictures pictures_;
    GpuShader vertexShader_;
    GpuShader pixelShader_;
    MeshPipelines pipelines_;
    MaterialEffects materialEffects_;
    bool effectMoves_ = false;
    bool rains_ = false;
    float seconds_ = 0;
    Area area_;
    WrapSamplers samplers_;
    GpuTexture white_;
    stratus::BufferSlice shared_;
    std::map<unsigned, stratus::BufferSlice> roomShared_;
    stratus::BufferSlice instances_;
    stratus::BufferSlice bones_;
    std::map<const LightState*, stratus::BufferSlice> lightSlices_;
    std::vector<std::uint32_t> bodyBones_;
    std::vector<std::vector<stagekit::Vec3>> bodyJoints_;
    std::vector<std::size_t> groupBodies_;
    Targets targets_;
    Targets sharp_;
    Mesh box_;
    Mesh ghost_;
    EffectLayer effects_;
    PlaceLayer place_;
    PictureFinish finish_;
    PictureCompose compose_;
    bool finishes_ = false;
    std::map<unsigned, Mesh> rooms_;
    std::map<unsigned, Mesh> solids_;
    std::map<unsigned, Mesh> addedSolids_;
    std::map<std::string, Actor> actors_;
    std::set<std::string> moving_;
    std::map<std::uint32_t, GpuBuffer> plants_;
    std::optional<Sky> sky_;
    std::map<unsigned, RoomLight> lights_;
    RoomLight defaultLight_;
    std::vector<Draw> draws_;
    std::vector<LaterDraw> later_;
    std::vector<Draw> backdrop_;
    std::optional<Draw> markers_;
    Draw handles_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
