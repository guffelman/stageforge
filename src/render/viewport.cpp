#include "render/viewport.hpp"

#include <algorithm>

#include "render/pipeline.hpp"

namespace stageforge {
namespace {

constexpr Float4 kEmptySky{0.24F, 0.25F, 0.27F, 1};

struct DrawVertex {
    Uint32 material = 0;
    Uint32 firstBone = 0;
    Uint32 skinned = 0;
    Uint32 ground = 0;
};

struct DrawPixel {
    Uint32 material = 0;
    Uint32 actor = 0;
    std::array<Uint32, 2> unused{};
};

struct FrameVertex {
    Mat4 projection{};
    std::array<std::array<float, 4>, 3> rows{};
};

SDL_GPUSamplerAddressMode addressMode(std::uint8_t wrap) {
    switch (wrap) {
        case 0: return SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
        case 2: return SDL_GPU_SAMPLERADDRESSMODE_MIRRORED_REPEAT;
        default: return SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
    }
}

Gpu<SDL_GPUSampler> makeSampler(SDL_GPUDevice* device, std::uint8_t wrapU, std::uint8_t wrapV) {
    SDL_GPUSamplerCreateInfo info{};
    info.min_filter = SDL_GPU_FILTER_LINEAR;
    info.mag_filter = SDL_GPU_FILTER_LINEAR;
    info.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;
    info.address_mode_u = addressMode(wrapU);
    info.address_mode_v = addressMode(wrapV);
    info.enable_anisotropy = true;
    info.max_anisotropy = 8;
    info.max_lod = 16;
    return owned(device, SDL_CreateGPUSampler(device, &info));
}

Gpu<SDL_GPUTexture> makeWhite(SDL_GPUDevice* device) {
    SDL_GPUCommandBuffer* commands = SDL_AcquireGPUCommandBuffer(device);
    auto out = uploadImage(device, commands, stagekit::Image(1, 1, {255, 255, 255, 255}));
    SDL_SubmitGPUCommandBuffer(commands);
    return out;
}

SDL_GPUDepthStencilTargetInfo clearedDepth(SDL_GPUTexture* texture) {
    SDL_GPUDepthStencilTargetInfo out{};
    out.texture = texture;
    out.clear_depth = 0;
    out.load_op = SDL_GPU_LOADOP_CLEAR;
    out.store_op = SDL_GPU_STOREOP_DONT_CARE;
    out.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
    out.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
    out.cycle = true;
    return out;
}

void setArea(SDL_GPURenderPass* pass, const Area& area) {
    const SDL_GPUViewport viewport{area.x, area.y, area.width, area.height, 0, 1};
    const SDL_Rect scissor{static_cast<int>(area.x), static_cast<int>(area.y),
                           static_cast<int>(area.width), static_cast<int>(area.height)};
    SDL_SetGPUViewport(pass, &viewport);
    SDL_SetGPUScissor(pass, &scissor);
}

}  // namespace

Viewport::Viewport(SDL_GPUDevice* device, SDL_GPUTextureFormat format)
    : device_(device),
      format_(format),
      vertexShader_(vertexShader(device)),
      pixelShader_(pixelShader(device)),
      white_(makeWhite(device)),
      instances_(device, SDL_GPU_BUFFERUSAGE_VERTEX),
      bones_(device, SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ),
      box_(device, cube()),
      defaultLight_(Lighting().at(0, kNoon, {})) {
    for (std::uint8_t u = 0; u < 3; ++u) {
        for (std::uint8_t v = 0; v < 3; ++v) {
            samplers_[u * 3 + v] = makeSampler(device, u, v);
        }
    }
}

void Viewport::addActor(const ActorData& data) {
    Actor actor;
    actor.data.animation = data.animation;
    actor.data.plant = data.plant;
    for (const ActorBody& body : data.bodies) {
        actor.meshes.emplace_back(device_, body.mesh);
        actor.data.bodies.push_back({{}, body.skeleton, body.inverseRest, body.attachedTo});
    }
    actors_.insert_or_assign(data.key, std::move(actor));
}

void Viewport::setAnimation(const std::string& key, const stagekit::JointAnimation& animation) {
    if (const auto found = actors_.find(key); found != actors_.end()) {
        found->second.data.animation = animation;
    }
}

void Viewport::clear() {
    rooms_.clear();
    solids_.clear();
    actors_.clear();
    sky_.reset();
}

bool Viewport::animated() const {
    return sky_ ||
           std::ranges::any_of(rooms_, [](const auto& room) { return room.second.animated(); }) ||
           std::ranges::any_of(actors_,
                               [](const auto& actor) { return actor.second.data.animated(); });
}

SDL_GPUGraphicsPipeline* Viewport::pipeline(const RenderState& state) {
    auto& pipeline = pipelines_[state];
    if (!pipeline) {
        pipeline = makePipeline(device_, {vertexShader_.get(), pixelShader_.get(), format_, state});
    }
    return pipeline.get();
}

const RoomLight& Viewport::roomLight(unsigned room) const {
    const auto found = lights_.find(room);
    return found != lights_.end() ? found->second : defaultLight_;
}

const LightState& Viewport::groupLight(const InstanceGroup& group) const {
    const RoomLight& light = roomLight(group.room);
    switch (group.light) {
        case LightKind::Ground: return light.ground;
        case LightKind::Grass: return light.grass;
        case LightKind::Actor: break;
    }
    return light.actors;
}

const RoomLight& Viewport::mainLight(const View& view) const {
    if (view.mainRoom) {
        return roomLight(*view.mainRoom);
    }
    return lights_.empty() ? defaultLight_ : lights_.begin()->second;
}

void Viewport::resize(Uint32 width, Uint32 height) {
    if (targets_.width == width && targets_.height == height) {
        return;
    }
    targets_.color =
        renderTarget(device_, format_, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET, width, height, kSamples);
    targets_.depth = renderTarget(device_, kDepthFormat, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
                                  width, height, kSamples);
    targets_.width = width;
    targets_.height = height;
}

void Viewport::updateLights(const View& view) {
    lights_.clear();
    if (view.lighting == nullptr) {
        return;
    }
    for (const auto& [room, mesh] : rooms_) {
        lights_[room] = view.lighting->at(room, view.hour, view.camera.eye);
    }
}

void Viewport::updatePoses(const Frame& frame, const View& view) {
    for (auto& [key, actor] : actors_) {
        actor.firstBones.clear();
    }
    const Wind& wind = mainLight(view).wind;
    std::vector<stagekit::Matrix> bones;
    for (const InstanceGroup& group : view.groups) {
        const auto found = actors_.find(group.key);
        if (found == actors_.end() || !found->second.firstBones.empty()) {
            continue;
        }
        Actor& actor = found->second;
        if (actor.pose.empty() || actor.data.animated()) {
            actor.pose = actor.data.skinMatrices(view.seconds, wind);
        }
        for (const auto& matrices : actor.pose) {
            actor.firstBones.push_back(static_cast<Uint32>(bones.size()));
            bones.insert(bones.end(), matrices.begin(), matrices.end());
        }
    }
    bones_.upload<stagekit::Matrix>(frame.commands, bones);
    for (auto& [room, mesh] : rooms_) {
        if (view.rooms.contains(room)) {
            mesh.animate(frame.commands, view.seconds);
        }
    }
}

void Viewport::addSky(const Frame& frame, const View& view, std::vector<Instance>& instances) {
    if (!sky_) {
        return;
    }
    const SkyFrame skyFrame{mainLight(view), view.camera, view.seconds};
    sky_->update(frame.commands, skyFrame);
    for (const SkyLayer& layer : sky_->layers(skyFrame)) {
        backdrop_.push_back({.mesh = layer.mesh,
                             .light = &defaultLight_.ground,
                             .firstInstance = static_cast<Uint32>(instances.size())});
        instances.push_back(layer.place);
    }
}

void Viewport::addRooms(const View& view) {
    for (const auto& [room, mesh] : rooms_) {
        if (view.rooms.contains(room)) {
            draws_.push_back({.mesh = &mesh, .light = &roomLight(room).ground});
        }
    }
}

void Viewport::addSolids(const View& view, std::vector<Instance>& instances) {
    constexpr float kSurface = 4;
    for (const auto& [room, mesh] : solids_) {
        if (view.solids && view.rooms.contains(room)) {
            draws_.push_back({.mesh = &mesh,
                              .light = &defaultLight_.ground,
                              .firstInstance = static_cast<Uint32>(instances.size())});
        }
    }
    instances.push_back({.tint = {1, 1, 1, kSurface}});
}

void Viewport::addGroups(const View& view, std::vector<Instance>& instances) {
    for (const InstanceGroup& group : view.groups) {
        const auto found = actors_.find(group.key);
        if (found == actors_.end()) {
            continue;
        }
        const Actor& actor = found->second;
        const bool isActor = group.light != LightKind::Ground;
        for (std::size_t index = 0; index < actor.meshes.size(); ++index) {
            draws_.push_back({.mesh = &actor.meshes[index],
                              .light = &groupLight(group),
                              .firstBone = actor.firstBones[index],
                              .skinned = isActor,
                              .actor = isActor,
                              .firstInstance = static_cast<Uint32>(instances.size()),
                              .instanceCount = static_cast<Uint32>(group.instances.size())});
        }
        instances.insert(instances.end(), group.instances.begin(), group.instances.end());
    }
}

Viewport::Draw Viewport::addBoxes(std::span<const Instance> boxes,
                                  std::vector<Instance>& instances) const {
    const Draw out{.mesh = &box_,
                   .light = &defaultLight_.actors,
                   .actor = true,
                   .firstInstance = static_cast<Uint32>(instances.size()),
                   .instanceCount = static_cast<Uint32>(boxes.size())};
    instances.insert(instances.end(), boxes.begin(), boxes.end());
    return out;
}

void Viewport::buildDraws(const Frame& frame, const View& view) {
    draws_.clear();
    backdrop_.clear();
    // Rooms draw with the first instance, which leaves them where they are.
    std::vector<Instance> instances(1);
    addSky(frame, view, instances);
    addRooms(view);
    addGroups(view, instances);
    addSolids(view, instances);
    if (!view.markers.empty()) {
        draws_.push_back(addBoxes(view.markers, instances));
    }
    handles_ = addBoxes(view.handles, instances);
    instances_.upload<Instance>(frame.commands, instances);
}

void Viewport::bind(SDL_GPURenderPass* pass, const Draw& draw) const {
    const std::array<SDL_GPUBufferBinding, 2> buffers{
        {{draw.mesh->vertices(), 0}, {instances_.get(), 0}}};
    SDL_BindGPUVertexBuffers(pass, 0, buffers.data(), buffers.size());
    const std::array<SDL_GPUBuffer*, 2> storage{draw.mesh->vertexMaterialBuffer(), bones_.get()};
    SDL_BindGPUVertexStorageBuffers(pass, 0, storage.data(), storage.size());
    SDL_GPUBuffer* pixelMaterials = draw.mesh->pixelMaterialBuffer();
    SDL_BindGPUFragmentStorageBuffers(pass, 0, &pixelMaterials, 1);
}

void Viewport::drawMesh(SDL_GPURenderPass* pass, SDL_GPUCommandBuffer* commands, const Draw& draw,
                        bool translucent) {
    bool bound = false;
    for (const Batch& batch : draw.mesh->batches()) {
        if (batch.translucent != translucent) {
            continue;
        }
        if (!bound) {
            bind(pass, draw);
            SDL_PushGPUVertexUniformData(commands, 2, draw.light, sizeof(LightState));
            SDL_PushGPUFragmentUniformData(commands, 1, draw.light, sizeof(LightState));
            bound = true;
        }
        SDL_BindGPUGraphicsPipeline(pass, pipeline(batch.state));
        std::array<SDL_GPUTextureSamplerBinding, stagekit::kTextureSlots> bindings{};
        for (std::size_t slot = 0; slot < bindings.size(); ++slot) {
            const TextureRef& texture = batch.textures[slot];
            const std::size_t wrapU = std::min<std::size_t>(texture.wrap[0], 2);
            const std::size_t wrapV = std::min<std::size_t>(texture.wrap[1], 2);
            SDL_GPUTexture* image = draw.mesh->image(texture);
            bindings[slot] = {image != nullptr ? image : white_.get(),
                              samplers_[wrapU * 3 + wrapV].get()};
        }
        SDL_BindGPUFragmentSamplers(pass, 0, bindings.data(), bindings.size());
        const auto material = static_cast<Uint32>(batch.material);
        const DrawVertex vertex{material, draw.firstBone, draw.skinned ? 1U : 0U, batch.ambient};
        const DrawPixel pixel{material, draw.actor ? 1U : 0U};
        SDL_PushGPUVertexUniformData(commands, 1, &vertex, sizeof(vertex));
        SDL_PushGPUFragmentUniformData(commands, 0, &pixel, sizeof(pixel));
        SDL_DrawGPUPrimitives(pass, static_cast<Uint32>(batch.count), draw.instanceCount,
                              static_cast<Uint32>(batch.first), draw.firstInstance);
    }
}

void Viewport::drawScene(const Frame& frame, const View& view) {
    const Float4& dome = mainLight(view).sky.dome;
    const bool dark = !sky_ && dome[0] + dome[1] + dome[2] <= 0;
    const Float4& sky = dark ? kEmptySky : dome;
    const bool resolve = view.handles.empty();
    SDL_GPUColorTargetInfo color{};
    color.texture = targets_.color.get();
    color.clear_color = {sky[0], sky[1], sky[2], 1};
    color.load_op = SDL_GPU_LOADOP_CLEAR;
    color.store_op = resolve ? SDL_GPU_STOREOP_RESOLVE : SDL_GPU_STOREOP_STORE;
    color.resolve_texture = resolve ? frame.target : nullptr;
    color.cycle = true;
    const SDL_GPUDepthStencilTargetInfo depth = clearedDepth(targets_.depth.get());
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(frame.commands, &color, 1, &depth);
    setArea(pass, view.area);
    for (const Draw& draw : backdrop_) {
        drawMesh(pass, frame.commands, draw, false);
    }
    for (const bool translucent : {false, true}) {
        for (const Draw& draw : draws_) {
            drawMesh(pass, frame.commands, draw, translucent);
        }
    }
    SDL_EndGPURenderPass(pass);
}

void Viewport::drawHandles(const Frame& frame, const View& view) {
    SDL_GPUColorTargetInfo color{};
    color.texture = targets_.color.get();
    color.load_op = SDL_GPU_LOADOP_LOAD;
    color.store_op = SDL_GPU_STOREOP_RESOLVE;
    color.resolve_texture = frame.target;
    const SDL_GPUDepthStencilTargetInfo depth = clearedDepth(targets_.depth.get());
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(frame.commands, &color, 1, &depth);
    setArea(pass, view.area);
    drawMesh(pass, frame.commands, handles_, false);
    SDL_EndGPURenderPass(pass);
}

void Viewport::draw(const Frame& frame, const View& view) {
    resize(frame.width, frame.height);
    updateLights(view);
    updatePoses(frame, view);
    buildDraws(frame, view);
    const FrameVertex shared{view.camera.projection, view.camera.rows};
    SDL_PushGPUVertexUniformData(frame.commands, 0, &shared, sizeof(shared));
    drawScene(frame, view);
    if (!view.handles.empty()) {
        drawHandles(frame, view);
    }
}

}  // namespace stageforge
