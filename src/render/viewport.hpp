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
#include "render/material_effects.hpp"
#include "render/mesh.hpp"
#include "render/place_layer.hpp"
#include "render/sky.hpp"
#include "scene/camera.hpp"
#include "scene/instance.hpp"
#include "scene/lighting.hpp"

namespace stageforge {

struct View {
    CameraView camera;
    Area area;
    const Lighting* lighting = nullptr;
    std::optional<PlaceLight> place;
    float hour = kNoon;
    float seconds = 0;
    std::span<const InstanceGroup> groups;
    std::span<const Instance> markers;
    std::span<const Instance> handles;
    std::span<const EffectInstance> effects;
    std::set<unsigned> rooms;
    std::function<stagekit::Matrix(unsigned)> shift;
    std::optional<unsigned> mainRoom;
    bool solids = false;
    bool outside = true;
};

class Viewport {
public:
    explicit Viewport(stratus::Device& device);

    void addRoom(unsigned room, const MeshData& data) {
        rooms_.erase(room);
        rooms_.try_emplace(room, pictures_, data);
    }
    void addSolid(unsigned room, const MeshData& data) {
        solids_.erase(room);
        solids_.try_emplace(room, pictures_, data);
    }
    void clearAddedSolids() { addedSolids_.clear(); }
    void addAddedSolid(unsigned room, const MeshData& data) {
        addedSolids_.try_emplace(room, pictures_, data);
    }
    void addActor(const ActorData& data);
    void setAnimation(const std::string& key, const stagekit::JointAnimation& animation);
    void setSky(const SkyData& data) { sky_.emplace(pictures_, data); }
    void clearSky() { sky_.reset(); }
    [[nodiscard]] MaterialEffects& materialEffects() { return materialEffects_; }
    void clear();
    [[nodiscard]] bool animated() const;
    void draw(const Frame& frame, const View& view);

private:
    struct Targets {
        GpuTexture color;
        GpuTexture depth;
        std::uint32_t width = 0;
        std::uint32_t height = 0;
    };
    struct Actor {
        ActorData data;
        std::vector<Mesh> meshes;
        std::vector<std::vector<stagekit::Matrix>> pose;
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
    };

    [[nodiscard]] stratus::PipelineHandle pipeline(const Batch& batch);
    [[nodiscard]] const RoomLight& roomLight(unsigned room) const;
    void resize(std::uint32_t width, std::uint32_t height);
    [[nodiscard]] const LightState& groupLight(const InstanceGroup& group) const;
    [[nodiscard]] const RoomLight& mainLight(const View& view) const;
    void updateLights(const View& view);
    void updatePoses(const Frame& frame, const View& view);
    void buildDraws(const Frame& frame, const View& view);
    void addSky(const Frame& frame, const View& view, std::vector<Instance>& instances);
    void addRooms(const View& view);
    void addSolids(const View& view, std::vector<Instance>& instances);
    [[nodiscard]] std::vector<PropDraw> addGroups(const View& view,
                                                  std::vector<Instance>& instances);
    [[nodiscard]] Draw addBoxes(std::span<const Instance> boxes,
                                std::vector<Instance>& instances) const;
    void bind(stratus::CommandList& commands, const Draw& draw);
    void writeCameras(stratus::CommandList& commands, const View& view);
    void bindLight(stratus::CommandList& commands, const LightState& light);
    void bindTextures(stratus::CommandList& commands, const Mesh& mesh, const Batch& batch) const;
    void drawMesh(stratus::CommandList& commands, const Draw& draw, bool translucent);
    void beginPass(const Frame& frame, const View& view, const stratus::RenderPassDesc& pass);
    void drawScene(const Frame& frame, const View& view);
    void drawHandles(const Frame& frame, const View& view);

    stratus::Device& device_;
    Pictures pictures_;
    GpuShader vertexShader_;
    GpuShader pixelShader_;
    std::map<RenderState, GpuPipeline> pipelines_;
    MaterialEffects materialEffects_;
    bool effectMoves_ = false;
    bool rains_ = false;
    float seconds_ = 0;
    Area area_;
    std::array<GpuSampler, 9> samplers_;
    GpuTexture white_;
    stratus::BufferSlice shared_;
    std::map<unsigned, stratus::BufferSlice> roomShared_;
    stratus::BufferSlice instances_;
    stratus::BufferSlice bones_;
    std::map<const LightState*, stratus::BufferSlice> lightSlices_;
    std::vector<std::uint32_t> bodyBones_;
    std::vector<std::size_t> groupBodies_;
    Targets targets_;
    Mesh box_;
    EffectLayer effects_;
    PlaceLayer place_;
    std::map<unsigned, Mesh> rooms_;
    std::map<unsigned, Mesh> solids_;
    std::map<unsigned, Mesh> addedSolids_;
    std::map<std::string, Actor> actors_;
    std::optional<Sky> sky_;
    std::map<unsigned, RoomLight> lights_;
    RoomLight defaultLight_;
    std::vector<Draw> draws_;
    std::vector<Draw> backdrop_;
    Draw handles_;
};

}  // namespace stageforge
