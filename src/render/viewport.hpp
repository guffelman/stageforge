#pragma once

#include <array>
#include <map>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <vector>

#include "assets/actor_models.hpp"
#include "render/gpu_buffer.hpp"
#include "render/instance.hpp"
#include "render/mesh.hpp"
#include "render/sky.hpp"
#include "scene/camera.hpp"
#include "scene/lighting.hpp"

namespace stageforge {

struct Frame {
    SDL_GPUCommandBuffer* commands = nullptr;
    SDL_GPUTexture* target = nullptr;
    Uint32 width = 0;
    Uint32 height = 0;
};

struct Area {
    float x = 0;
    float y = 0;
    float width = 1;
    float height = 1;

    [[nodiscard]] float aspect() const { return width / height; }
    [[nodiscard]] bool contains(float px, float py) const {
        return px >= x && py >= y && px < x + width && py < y + height;
    }
};

struct View {
    CameraView camera;
    Area area;
    const Lighting* lighting = nullptr;
    float hour = kNoon;
    float seconds = 0;
    std::span<const InstanceGroup> groups;
    std::span<const Instance> markers;
    std::span<const Instance> handles;
    std::set<unsigned> rooms;
    std::optional<unsigned> mainRoom;
    bool solids = false;
};

class Viewport {
public:
    Viewport(SDL_GPUDevice* device, SDL_GPUTextureFormat format);

    void addRoom(unsigned room, const MeshData& data) {
        rooms_.erase(room);
        rooms_.try_emplace(room, device_, data);
    }
    void addSolid(unsigned room, const MeshData& data) {
        solids_.erase(room);
        solids_.try_emplace(room, device_, data);
    }
    void addActor(const ActorData& data);
    void setAnimation(const std::string& key, const stagekit::JointAnimation& animation);
    void setSky(const SkyData& data) { sky_.emplace(device_, data); }
    void clear();
    [[nodiscard]] bool animated() const;
    void draw(const Frame& frame, const View& view);

private:
    struct Targets {
        Gpu<SDL_GPUTexture> color;
        Gpu<SDL_GPUTexture> depth;
        Uint32 width = 0;
        Uint32 height = 0;
    };
    struct Actor {
        ActorData data;
        std::vector<Mesh> meshes;
        std::vector<std::vector<stagekit::Matrix>> pose;
        std::vector<Uint32> firstBones;
    };
    struct Draw {
        const Mesh* mesh = nullptr;
        const LightState* light = nullptr;
        Uint32 firstBone = 0;
        bool skinned = false;
        bool actor = false;
        Uint32 firstInstance = 0;
        Uint32 instanceCount = 1;
    };

    [[nodiscard]] SDL_GPUGraphicsPipeline* pipeline(const RenderState& state);
    [[nodiscard]] const RoomLight& roomLight(unsigned room) const;
    void resize(Uint32 width, Uint32 height);
    [[nodiscard]] const LightState& groupLight(const InstanceGroup& group) const;
    [[nodiscard]] const RoomLight& mainLight(const View& view) const;
    void updateLights(const View& view);
    void updatePoses(const Frame& frame, const View& view);
    void buildDraws(const Frame& frame, const View& view);
    void addSky(const Frame& frame, const View& view, std::vector<Instance>& instances);
    void addRooms(const View& view);
    void addSolids(const View& view, std::vector<Instance>& instances);
    void addGroups(const View& view, std::vector<Instance>& instances);
    [[nodiscard]] Draw addBoxes(std::span<const Instance> boxes,
                                std::vector<Instance>& instances) const;
    void bind(SDL_GPURenderPass* pass, const Draw& draw) const;
    void drawMesh(SDL_GPURenderPass* pass, SDL_GPUCommandBuffer* commands, const Draw& draw,
                  bool translucent);
    void drawScene(const Frame& frame, const View& view);
    void drawHandles(const Frame& frame, const View& view);

    SDL_GPUDevice* device_;
    SDL_GPUTextureFormat format_;
    Gpu<SDL_GPUShader> vertexShader_;
    Gpu<SDL_GPUShader> pixelShader_;
    std::map<RenderState, Gpu<SDL_GPUGraphicsPipeline>> pipelines_;
    std::array<Gpu<SDL_GPUSampler>, 9> samplers_;
    Gpu<SDL_GPUTexture> white_;
    GpuBuffer instances_;
    GpuBuffer bones_;
    Targets targets_;
    Mesh box_;
    std::map<unsigned, Mesh> rooms_;
    std::map<unsigned, Mesh> solids_;
    std::map<std::string, Actor> actors_;
    std::optional<Sky> sky_;
    std::map<unsigned, RoomLight> lights_;
    RoomLight defaultLight_;
    std::vector<Draw> draws_;
    std::vector<Draw> backdrop_;
    Draw handles_;
};

}  // namespace stageforge
