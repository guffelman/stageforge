#include "render/viewport.hpp"

#include <algorithm>
#include <iterator>

#include "render/pipeline.hpp"

namespace stageforge {
namespace {

constexpr Float4 kEmptySky{0.24F, 0.25F, 0.27F, 1};
constexpr std::uint32_t kFrameSlot = 0;
constexpr std::uint32_t kLightSlot = 1;
constexpr std::uint32_t kVertexMaterialSlot = 0;
constexpr std::uint32_t kBoneSlot = 1;
constexpr std::uint32_t kPixelMaterialSlot = 2;

struct DrawConstants {
    std::uint32_t material = 0;
    std::uint32_t firstBone = 0;
    std::uint32_t skinned = 0;
    std::uint32_t ground = 0;
    std::uint32_t actor = 0;
    float seconds = 0;
    std::array<float, 2> viewCorner{};
    std::array<float, 2> viewSize{};
};

struct FrameVertex {
    Mat4 projection{};
    std::array<std::array<float, 4>, 3> rows{};
};

bool castsShadow(const Instance& instance, const stagekit::Bounds& bounds,
                 const stagekit::Vec3& eye) {
    const stagekit::Matrix place(instance.place);
    const stagekit::Vec3 half = place.direction(bounds.size() * 0.5F);
    return stagekit::length(place.point(bounds.center()) - eye) - stagekit::length(half) <
           kShadowSight;
}

void setArea(stratus::CommandList& commands, const Area& area) {
    commands.setViewport({area.x, area.y, area.width, area.height, 0, 1});
    commands.setScissor({static_cast<std::int32_t>(area.x), static_cast<std::int32_t>(area.y),
                         static_cast<std::uint32_t>(area.width),
                         static_cast<std::uint32_t>(area.height)});
}

}  // namespace

Viewport::Viewport(stratus::Device& device)
    : device_(device),
      pictures_(device),
      vertexShader_(vertexShader(device)),
      pixelShader_(pixelShader(device)),
      materialEffects_(device),
      white_(uploadImage(device, stagekit::Image(1, 1, {255, 255, 255, 255}))),
      box_(pictures_, cube()),
      effects_(device),
      place_(device),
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
        actor.meshes.emplace_back(pictures_, body.mesh);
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
    addedSolids_.clear();
    actors_.clear();
    sky_.reset();
    pictures_.forgetUnused();
}

bool Viewport::animated() const {
    return sky_ || effectMoves_ || rains_ ||
           std::ranges::any_of(rooms_, [](const auto& room) { return room.second.animated(); }) ||
           std::ranges::any_of(actors_,
                               [](const auto& actor) { return actor.second.data.animated(); });
}

stratus::PipelineHandle Viewport::pipeline(const Batch& batch) {
    MaterialEffect* effect = batch.effect.empty() ? nullptr : materialEffects_.find(batch.effect);
    effectMoves_ |= effect != nullptr && effect->moves;
    auto& pipeline = (effect != nullptr ? effect->pipelines : pipelines_)[batch.state];
    if (!pipeline) {
        const GpuShader& pixel = effect != nullptr ? effect->shader : pixelShader_;
        pipeline = makePipeline(device_, {vertexShader_.get(), pixel.get()}, batch.state);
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
        case LightKind::Baked: return light.baked;
        case LightKind::Grass: return light.grass;
        case LightKind::Scenery: return light.scenery;
        case LightKind::Place:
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

void Viewport::resize(std::uint32_t width, std::uint32_t height) {
    if (targets_.width == width && targets_.height == height) {
        return;
    }
    targets_.color = renderTarget(device_, kColorFormat, width, height, kSamples);
    targets_.depth = renderTarget(device_, kDepthFormat, width, height, kSamples);
    targets_.width = width;
    targets_.height = height;
}

void Viewport::updateLights(const View& view) {
    lights_.clear();
    if (view.lighting == nullptr) {
        return;
    }
    for (const auto& [room, mesh] : rooms_) {
        const stagekit::Vec3 eye = view.shift(room).inverse().point(view.camera.eye);
        lights_[room] = view.lighting->at(room, view.hour, eye);
        if (!view.outside) {
            lights_[room].clearFog();
        }
    }
}

void Viewport::updatePoses(const Frame& frame, const View& view) {
    for (auto& [key, actor] : actors_) {
        actor.firstBody.reset();
    }
    bodyBones_.clear();
    groupBodies_.clear();
    const Wind& wind = mainLight(view).wind;
    std::vector<stagekit::Matrix> bones;
    const auto addPose = [&](const std::vector<std::vector<stagekit::Matrix>>& pose) {
        const std::size_t firstBody = bodyBones_.size();
        for (const auto& matrices : pose) {
            bodyBones_.push_back(static_cast<std::uint32_t>(bones.size()));
            bones.insert(bones.end(), matrices.begin(), matrices.end());
        }
        return firstBody;
    };
    for (const InstanceGroup& group : view.groups) {
        std::size_t& firstBody = groupBodies_.emplace_back(0);
        const auto found = actors_.find(group.key);
        if (found == actors_.end()) {
            continue;
        }
        Actor& actor = found->second;
        if (actor.data.fits(group.bones)) {
            firstBody = addPose(actor.data.skinMatrices(group.bones));
            continue;
        }
        if (!actor.firstBody) {
            if (actor.pose.empty() || actor.data.animated()) {
                actor.pose = actor.data.skinMatrices(view.seconds, wind);
            }
            actor.firstBody = addPose(actor.pose);
        }
        firstBody = *actor.firstBody;
    }
    bones_ = frameData<stagekit::Matrix>(*frame.commands, bones, stratus::BufferUsage::Storage);
    for (auto& [room, mesh] : rooms_) {
        if (view.rooms.contains(room) && mesh.animated()) {
            mesh.animate(view.seconds);
            mesh.writeVertexMaterials(*frame.commands);
        }
    }
}

void Viewport::addSky(const Frame& frame, const View& view, std::vector<Instance>& instances) {
    if (!sky_ || !view.outside) {
        return;
    }
    const SkyFrame skyFrame{mainLight(view), view.camera, view.seconds};
    sky_->update(*frame.commands, skyFrame);
    for (const SkyLayer& layer : sky_->layers(skyFrame)) {
        backdrop_.push_back({.mesh = layer.mesh,
                             .light = &defaultLight_.ground,
                             .firstInstance = static_cast<std::uint32_t>(instances.size())});
        instances.push_back(layer.place);
    }
}

void Viewport::addRooms(const View& view) {
    for (const auto& [room, mesh] : rooms_) {
        if (view.rooms.contains(room)) {
            draws_.push_back({.mesh = &mesh, .light = &roomLight(room).ground, .room = room});
        }
    }
}

void Viewport::addSolids(const View& view, std::vector<Instance>& instances) {
    const auto show = [&](const std::map<unsigned, Mesh>& solids) {
        for (const auto& [room, mesh] : solids) {
            if (view.solids && view.rooms.contains(room)) {
                draws_.push_back({.mesh = &mesh,
                                  .light = &defaultLight_.ground,
                                  .room = room,
                                  .firstInstance = static_cast<std::uint32_t>(instances.size())});
            }
        }
    };
    show(solids_);
    show(addedSolids_);
    instances.push_back({.tint = {1, 1, 1, kSurfaceMode}});
}

std::vector<PropDraw> Viewport::addGroups(const View& view, std::vector<Instance>& instances) {
    std::vector<PropDraw> props;
    for (std::size_t at = 0; at < view.groups.size(); ++at) {
        const InstanceGroup& group = view.groups[at];
        const auto found = actors_.find(group.key);
        if (found == actors_.end()) {
            continue;
        }
        const Actor& actor = found->second;
        const auto first = static_cast<std::uint32_t>(instances.size());
        const auto count = static_cast<std::uint32_t>(group.instances.size());
        instances.insert(instances.end(), group.instances.begin(), group.instances.end());
        if (group.light == LightKind::Place) {
            const auto added = std::span(instances).subspan(first);
            const auto casters = static_cast<std::uint32_t>(
                added.size() - std::ranges::partition(added, [&](const Instance& instance) {
                                   return castsShadow(instance, actor.data.bounds, view.camera.eye);
                               }).size());
            std::ranges::transform(actor.meshes, std::back_inserter(props), [&](const Mesh& mesh) {
                return PropDraw{&mesh, first, count, casters};
            });
            continue;
        }
        const bool isActor = group.light != LightKind::Ground && group.light != LightKind::Baked;
        for (std::size_t index = 0; index < actor.meshes.size(); ++index) {
            draws_.push_back({.mesh = &actor.meshes[index],
                              .light = &groupLight(group),
                              .room = group.room,
                              .firstBone = bodyBones_[groupBodies_[at] + index],
                              .visibleShapes = group.visibleShapes,
                              .skinned = isActor,
                              .actor = isActor,
                              .firstInstance = first,
                              .instanceCount = count});
        }
    }
    return props;
}

Viewport::Draw Viewport::addBoxes(std::span<const Instance> boxes,
                                  std::vector<Instance>& instances) const {
    const Draw out{.mesh = &box_,
                   .light = &defaultLight_.actors,
                   .actor = true,
                   .firstInstance = static_cast<std::uint32_t>(instances.size()),
                   .instanceCount = static_cast<std::uint32_t>(boxes.size())};
    instances.insert(instances.end(), boxes.begin(), boxes.end());
    return out;
}

void Viewport::buildDraws(const Frame& frame, const View& view) {
    draws_.clear();
    backdrop_.clear();
    std::vector<Instance> instances(1);
    addSky(frame, view, instances);
    addRooms(view);
    std::vector<PropDraw> props = addGroups(view, instances);
    addSolids(view, instances);
    if (!view.markers.empty()) {
        draws_.push_back(addBoxes(view.markers, instances));
    }
    handles_ = addBoxes(view.handles, instances);
    instances_ = frameData<Instance>(*frame.commands, instances, stratus::BufferUsage::Vertex);
    place_.setDraws(std::move(props), instances_);
}

void Viewport::writeCameras(stratus::CommandList& commands, const View& view) {
    const auto write = [&](const CameraView& camera) {
        const FrameVertex shared{camera.projection, camera.rows};
        return frameData<FrameVertex>(commands, {&shared, 1}, stratus::BufferUsage::Uniform);
    };
    shared_ = write(view.camera);
    roomShared_.clear();
    for (const unsigned room : view.rooms) {
        roomShared_[room] = write(view.camera.within(view.shift(room)));
    }
}

void Viewport::bindLight(stratus::CommandList& commands, const LightState& light) {
    stratus::BufferSlice& slice = lightSlices_[&light];
    if (!slice) {
        slice = frameData<LightState>(commands, {&light, 1}, stratus::BufferUsage::Uniform);
    }
    commands.setUniformBuffer(kLightSlot, slice.buffer, slice.offset);
}

void Viewport::bind(stratus::CommandList& commands, const Draw& draw) {
    const stratus::BufferSlice& vertexMaterials = draw.mesh->vertexMaterialSlice();
    const stratus::BufferSlice& pixelMaterials = draw.mesh->pixelMaterialSlice();
    const auto moved = draw.room ? roomShared_.find(*draw.room) : roomShared_.end();
    const stratus::BufferSlice& shared = moved != roomShared_.end() ? moved->second : shared_;
    commands.setUniformBuffer(kFrameSlot, shared.buffer, shared.offset);
    commands.setVertexBuffer(0, draw.mesh->vertices());
    commands.setVertexBuffer(1, instances_.buffer, instances_.offset);
    if (draw.mesh->triangles()) {
        commands.setIndexBuffer(draw.mesh->triangles(), stratus::IndexType::Uint32);
    }
    commands.setBuffer(kVertexMaterialSlot, vertexMaterials.buffer, vertexMaterials.offset);
    commands.setBuffer(kBoneSlot, bones_.buffer, bones_.offset);
    commands.setBuffer(kPixelMaterialSlot, pixelMaterials.buffer, pixelMaterials.offset);
    bindLight(commands, *draw.light);
}

void Viewport::bindTextures(stratus::CommandList& commands, const Mesh& mesh,
                            const Batch& batch) const {
    for (std::uint32_t slot = 0; slot < batch.textures.size(); ++slot) {
        const TextureRef& texture = batch.textures[slot];
        const std::size_t wrapU = std::min<std::size_t>(texture.wrap[0], 2);
        const std::size_t wrapV = std::min<std::size_t>(texture.wrap[1], 2);
        const stratus::TextureHandle image = mesh.image(texture);
        commands.setTexture(slot, image ? image : white_.get());
        commands.setSampler(slot, samplers_[wrapU * 3 + wrapV].get());
    }
}

void Viewport::drawMesh(stratus::CommandList& commands, const Draw& draw, bool translucent) {
    bool bound = false;
    for (const Batch& batch : draw.mesh->batches()) {
        const bool isHidden =
            batch.shape < kShapeBits && (draw.visibleShapes >> batch.shape & 1U) == 0;
        if (batch.translucent != translucent || isHidden) {
            continue;
        }
        if (!bound) {
            bind(commands, draw);
            bound = true;
        }
        commands.setPipeline(pipeline(batch));
        bindTextures(commands, *draw.mesh, batch);
        const DrawConstants constants{.material = static_cast<std::uint32_t>(batch.material),
                                      .firstBone = draw.firstBone,
                                      .skinned = draw.skinned ? 1U : 0U,
                                      .ground = batch.ambient,
                                      .actor = draw.actor ? 1U : 0U,
                                      .seconds = seconds_,
                                      .viewCorner = {area_.x, area_.y},
                                      .viewSize = {area_.width, area_.height}};
        commands.setConstants(std::as_bytes(std::span(&constants, 1)));
        const auto count = static_cast<std::uint32_t>(batch.count);
        const auto first = static_cast<std::uint32_t>(batch.first);
        if (draw.mesh->triangles()) {
            commands.drawIndexed(count, draw.instanceCount, first, 0, draw.firstInstance);
        } else {
            commands.draw(count, draw.instanceCount, first, draw.firstInstance);
        }
    }
}

void Viewport::beginPass(const Frame& frame, const View& view,
                         const stratus::RenderPassDesc& pass) {
    frame.commands->beginRenderPass(pass);
    setArea(*frame.commands, view.area);
}

void Viewport::drawScene(const Frame& frame, const View& view) {
    const Float4& dome = mainLight(view).sky.dome;
    const bool dark = !sky_ && dome[0] + dome[1] + dome[2] <= 0;
    const Float4& sky = dark || !view.outside ? kEmptySky : dome;
    const bool resolve = view.handles.empty();
    beginPass(frame, view,
              {.target = targets_.color.get(),
               .clearColor = {sky[0], sky[1], sky[2], 1},
               .depthStencil = targets_.depth.get(),
               .clearDepth = 0,
               .resolveTarget = resolve ? frame.target : stratus::TextureHandle{}});
    if (view.place) {
        place_.drawSky(*frame.commands);
    }
    for (const Draw& draw : backdrop_) {
        drawMesh(*frame.commands, draw, false);
    }
    for (const bool translucent : {false, true}) {
        if (view.place) {
            place_.draw(*frame.commands, translucent);
        }
        for (const Draw& draw : draws_) {
            drawMesh(*frame.commands, draw, translucent);
        }
    }
    effects_.draw(*frame.commands, shared_);
    if (view.place) {
        place_.drawWeather(*frame.commands);
    }
    frame.commands->endRenderPass();
}

void Viewport::drawHandles(const Frame& frame, const View& view) {
    beginPass(frame, view,
              {.target = targets_.color.get(),
               .clear = false,
               .depthStencil = targets_.depth.get(),
               .clearDepth = 0,
               .resolveTarget = frame.target});
    drawMesh(*frame.commands, handles_, false);
    frame.commands->endRenderPass();
}

void Viewport::draw(const Frame& frame, const View& view) {
    resize(frame.width, frame.height);
    lightSlices_.clear();
    effectMoves_ = false;
    rains_ = view.place && view.place->day.rain > 0;
    seconds_ = view.seconds;
    area_ = view.area;
    updateLights(view);
    updatePoses(frame, view);
    buildDraws(frame, view);
    effects_.prepare(frame, view.effects, view.camera);
    writeCameras(*frame.commands, view);
    if (view.place) {
        place_.prepare(frame, *view.place, view.camera, view.seconds);
        place_.drawShadows(*frame.commands);
    }
    drawScene(frame, view);
    if (!view.handles.empty()) {
        drawHandles(frame, view);
    }
}

}  // namespace stageforge
