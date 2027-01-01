#include "render/viewport.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <utility>

#include "render/glass_order.hpp"
#include "render/pipeline.hpp"

namespace stageforge {
namespace {

struct PatchData {
    std::array<float, 4> corner{};
    std::array<float, 4> span{};
    std::array<float, 4> reach{};
};

PatchData patchData(const PlantPatch& patch) {
    const stagekit::Vec3& low = patch.box.low;
    const stagekit::Vec3 size = patch.box.size();
    return {.corner = {low.x, low.y, low.z, patch.sizes[0]},
            .span = {size.x, size.y, size.z, patch.sizes[1]},
            .reach = {patch.nearest, patch.fadeFrom, patch.farthest, kPlantFade}};
}

constexpr Float4 kEmptySky{0.24F, 0.25F, 0.27F, 1};
constexpr float kGolden = 0.618034F;
constexpr float kSpreadAcross = 0.7548777F;
constexpr float kSpreadUp = 0.5698403F;
constexpr std::uint32_t kFrameSlot = 0;
constexpr std::uint32_t kLightSlot = 1;
constexpr std::uint32_t kVertexMaterialSlot = 0;
constexpr std::uint32_t kBoneSlot = 1;
constexpr std::uint32_t kPixelMaterialSlot = 2;
constexpr std::uint8_t kBlends = 1;
constexpr std::uint8_t kSourceAlpha = 4;
constexpr std::uint8_t kLeftOver = 5;
constexpr std::uint8_t kFarther = 4;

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

MeshData behindThings(MeshData mesh) {
    for (Batch& batch : mesh.batches) {
        batch.translucent = true;
        batch.state = {.blend = kBlends,
                       .source = kSourceAlpha,
                       .target = kLeftOver,
                       .depthTest = kFarther,
                       .writesDepth = false};
    }
    return mesh;
}

bool castsShadow(const Instance& instance, const stagekit::Bounds& bounds,
                 const stagekit::Vec3& eye, float shadowSight) {
    const stagekit::Matrix place(instance.place);
    const stagekit::Vec3 half = place.direction(bounds.size() * 0.5F);
    return stagekit::length(place.point(bounds.center()) - eye) - stagekit::length(half) <
           shadowSight;
}

void addSteps(const Mesh& mesh, const InstanceGroup& group, const stagekit::Bounds& bounds,
              const stagekit::Vec3& eye, float shadowSight, std::vector<Instance>& instances,
              std::vector<PropDraw>& out) {
    for (std::size_t step = 0; step < mesh.stepCount(); ++step) {
        const std::size_t first = instances.size();
        const StepBands bands = mesh.bandsOf(step, group.sight);
        std::ranges::copy_if(
            group.instances, std::back_inserter(instances), [&](const Instance& instance) {
                const stagekit::Vec3 at = stagekit::Matrix(instance.place).point({});
                return bands.shows(stagekit::length(at - eye));
            });
        const auto added = std::span(instances).subspan(first);
        if (added.empty()) {
            continue;
        }
        const std::size_t distant = std::ranges::partition(added, [&](const Instance& instance) {
                                        return castsShadow(instance, bounds, eye, shadowSight);
                                    }).size();
        out.push_back({.mesh = &mesh,
                       .firstInstance = static_cast<std::uint32_t>(first),
                       .instanceCount = static_cast<std::uint32_t>(added.size()),
                       .casterCount = static_cast<std::uint32_t>(added.size() - distant),
                       .step = step,
                       .bands = bands});
    }
}

void setArea(stratus::CommandList& commands, const Area& area) {
    commands.setViewport({area.x, area.y, area.width, area.height, 0, 1});
    commands.setScissor({static_cast<std::int32_t>(area.x), static_cast<std::int32_t>(area.y),
                         static_cast<std::uint32_t>(area.width),
                         static_cast<std::uint32_t>(area.height)});
}

stratus::BufferSlice cameraSlice(stratus::CommandList& commands, const CameraView& camera) {
    const FrameVertex shared{camera.projection, camera.rows};
    return frameData<FrameVertex>(commands, {&shared, 1}, stratus::BufferUsage::Uniform);
}

float spreadShare(unsigned still, float step) {
    const float share = static_cast<float>(still) * step;
    return share - std::floor(share);
}

CameraView shaken(const View& view) {
    const float across = (spreadShare(view.still, kSpreadAcross) - 0.5F) * 2 / view.area.width;
    const float up = (spreadShare(view.still, kSpreadUp) - 0.5F) * 2 / view.area.height;
    CameraView out = view.camera;
    for (std::size_t column = 0; column < 4; ++column) {
        const float depth = out.projection[column * 4 + 3];
        out.projection[column * 4] += across * depth;
        out.projection[column * 4 + 1] += up * depth;
    }
    return out;
}

Area wholePixels(const Area& area, const Frame& frame) {
    const float left = std::round(area.x);
    const float top = std::round(area.y);
    const auto held = [](float size, float most) {
        return std::clamp(std::round(size), 1.0F, most);
    };
    return {left, top, held(area.width, static_cast<float>(frame.width) - left),
            held(area.height, static_cast<float>(frame.height) - top)};
}

float bloomOf(const View& view) { return view.quality.blooms ? view.place->day.bloom : 0; }

}  // namespace

Viewport::Viewport(stratus::Device& device)
    : device_(device),
      pictures_(device),
      vertexShader_(vertexShader(device)),
      pixelShader_(pixelShader(device)),
      materialEffects_(device),
      samplers_(device),
      white_(uploadImage(device, stagekit::Image(1, 1, {255, 255, 255, 255}))),
      box_(pictures_, cube()),
      ghost_(pictures_, behindThings(cube())),
      effects_(device),
      place_(device),
      finish_(device),
      compose_(device),
      defaultLight_(Lighting().at(0, kNoon, {})) {}

void Viewport::addActor(const ActorData& data) {
    Actor actor;
    actor.data.animation = data.animation;
    actor.data.plant = data.plant;
    actor.data.bounds = data.bounds;
    for (const ActorBody& body : data.bodies) {
        actor.meshes.emplace_back(pictures_, body.mesh);
        actor.data.bodies.push_back({{}, body.skeleton, body.inverseRest, body.attachedTo});
    }
    actors_.insert_or_assign(data.key, std::move(actor));
    markMoving(data.key);
    ++revision_;
}

void Viewport::removeActor(const std::string& key) {
    actors_.erase(key);
    moving_.erase(key);
    ++revision_;
}

void Viewport::markMoving(const std::string& key) {
    const Actor& actor = actors_.at(key);
    if (actor.data.animated() || std::ranges::any_of(actor.meshes, &Mesh::animated)) {
        moving_.insert(key);
    } else {
        moving_.erase(key);
    }
}

void Viewport::setAnimation(const std::string& key, const stagekit::JointAnimation& animation) {
    if (const auto found = actors_.find(key); found != actors_.end()) {
        found->second.data.animation = animation;
        markMoving(key);
        ++revision_;
    }
}

void Viewport::clear() {
    rooms_.clear();
    solids_.clear();
    addedSolids_.clear();
    actors_.clear();
    moving_.clear();
    plants_.clear();
    sky_.reset();
    pictures_.forgetUnused();
    finish_.forget();
    ++revision_;
}

bool Viewport::animated() const {
    return sky_ || effectMoves_ || rains_ || !moving_.empty() ||
           std::ranges::any_of(rooms_, [](const auto& room) { return room.second.animated(); });
}

stratus::PipelineHandle Viewport::pipeline(const Batch& batch, std::uint32_t samples) {
    MaterialEffect* effect = batch.effect.empty() ? nullptr : materialEffects_.find(batch.effect);
    effectMoves_ |= effect != nullptr && effect->moves;
    auto& pipeline = (effect != nullptr ? effect->pipelines : pipelines_)[{samples, batch.state}];
    if (!pipeline) {
        const GpuShader& pixel = effect != nullptr ? effect->shader : pixelShader_;
        pipeline = makePipeline(device_, {vertexShader_.get(), pixel.get()}, batch.state, samples);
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

Float4 Viewport::backColor(const View& view) const {
    const Float4& dome = mainLight(view).sky.dome;
    const bool dark = !sky_ && dome[0] + dome[1] + dome[2] <= 0;
    return dark || !view.outside ? kEmptySky : dome;
}

void Viewport::resize(Targets& targets, std::uint32_t width, std::uint32_t height,
                      std::uint32_t samples, bool isPassing) {
    if (targets.width == width && targets.height == height && targets.samples == samples) {
        return;
    }
    targets.color = samples > 1
                        ? renderTarget(device_, kColorFormat, width, height, samples, isPassing)
                        : GpuTexture{};
    targets.depth = renderTarget(device_, kDepthFormat, width, height, samples, isPassing);
    targets.marks = {};
    targets.width = width;
    targets.height = height;
    targets.samples = samples;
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
    bodyJoints_.clear();
    groupBodies_.clear();
    const Wind& wind = mainLight(view).wind;
    std::vector<stagekit::Matrix> bones;
    const auto addPose = [&](const std::vector<std::vector<stagekit::Matrix>>& pose,
                             const std::vector<std::vector<stagekit::Vec3>>& joints) {
        const std::size_t firstBody = bodyBones_.size();
        for (const auto& matrices : pose) {
            bodyBones_.push_back(static_cast<std::uint32_t>(bones.size()));
            bones.insert(bones.end(), matrices.begin(), matrices.end());
        }
        bodyJoints_.insert(bodyJoints_.end(), joints.begin(), joints.end());
        return firstBody;
    };
    for (const InstanceGroup& group : view.groups) {
        std::size_t& firstBody = groupBodies_.emplace_back(0);
        if (group.light == LightKind::Place) {
            continue;
        }
        const auto found = actors_.find(group.key);
        if (found == actors_.end()) {
            continue;
        }
        Actor& actor = found->second;
        for (Mesh& mesh : actor.meshes) {
            if (mesh.animated()) {
                mesh.animate(view.seconds);
                mesh.writeVertexMaterials(*frame.commands);
            }
        }
        if (actor.data.fits(group.bones)) {
            firstBody =
                addPose(actor.data.skinMatrices(group.bones), actor.data.jointPoints(group.bones));
            continue;
        }
        if (!actor.firstBody) {
            if (actor.pose.empty() || actor.data.animated()) {
                actor.pose = actor.data.skinMatrices(view.seconds, wind);
                actor.joints = actor.data.jointPoints(view.seconds);
            }
            actor.firstBody = addPose(actor.pose, actor.joints);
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

void Viewport::addRooms(const View& view, GameOrder& order) {
    for (const auto& [room, mesh] : rooms_) {
        if (view.rooms.contains(room)) {
            order.addRoom(draws_.size(), mesh.batches(), kAllShapes, 1);
            draws_.push_back(
                {.mesh = &mesh, .light = &roomLight(room).ground, .room = room, .isOrdered = true});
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

PropDraws Viewport::addGroups(const View& view, std::vector<Instance>& instances,
                              GameOrder& order) {
    PropDraws out;
    GlassOrder glass(view.camera);
    for (std::size_t at = 0; at < view.groups.size(); ++at) {
        const InstanceGroup& group = view.groups[at];
        const auto found = actors_.find(group.key);
        if (found == actors_.end()) {
            continue;
        }
        const Actor& actor = found->second;
        if (group.light == LightKind::Place) {
            for (const Mesh& mesh : actor.meshes) {
                addSteps(mesh, group, actor.data.bounds, view.camera.eye,
                         shadowSight(view.quality.shadowReach), instances, out.props);
                for (const Instance& instance : group.instances) {
                    glass.add(mesh, instance, actor.data.bounds, group.sight);
                }
            }
            continue;
        }
        const auto first = static_cast<std::uint32_t>(instances.size());
        const auto count = static_cast<std::uint32_t>(group.instances.size());
        instances.insert(instances.end(), group.instances.begin(), group.instances.end());
        const bool isActor = group.light != LightKind::Ground && group.light != LightKind::Baked;
        for (std::size_t index = 0; index < actor.meshes.size(); ++index) {
            const std::vector<Batch>& batches = actor.meshes[index].batches();
            const std::size_t body = groupBodies_[at] + index;
            if (isActor) {
                order.addActor(draws_.size(), batches, group.visibleShapes, bodyJoints_[body],
                               group.instances);
            } else {
                order.addRoom(draws_.size(), batches, group.visibleShapes, count);
            }
            draws_.push_back({.mesh = &actor.meshes[index],
                              .light = &groupLight(group),
                              .room = group.room,
                              .firstBone = bodyBones_[body],
                              .visibleShapes = group.visibleShapes,
                              .skinned = isActor,
                              .actor = isActor,
                              .firstInstance = first,
                              .instanceCount = count,
                              .isOrdered = true});
        }
    }
    out.glass = glass.finish(instances);
    return out;
}

void Viewport::addPlants(const PlantBlock& block) {
    plants_.erase(block.region);
    if (!block.pieces.empty()) {
        plants_.emplace(block.region, makeBuffer<PlantPiece>(device_, block.pieces,
                                                             stratus::BufferUsage::Vertex));
    }
    ++revision_;
}

std::vector<PlantLot> Viewport::plantLots(stratus::CommandList& commands, const View& view) const {
    std::vector<PlantLot> out;
    for (const auto& [region, patch] : view.plants) {
        const auto pieces = plants_.find(region);
        const auto actor = actors_.find(patch.model);
        if (pieces == plants_.end() || actor == actors_.end()) {
            continue;
        }
        const PatchData data = patchData(patch);
        const stratus::BufferSlice slice =
            frameData<PatchData>(commands, {&data, 1}, stratus::BufferUsage::Uniform);
        for (const Mesh& mesh : actor->second.meshes) {
            out.push_back({&mesh, pieces->second.get(), patch.first, patch.count, slice});
        }
    }
    return out;
}

Viewport::Draw Viewport::addBoxes(const Mesh& mesh, std::span<const Instance> boxes,
                                  std::vector<Instance>& instances) const {
    const Draw out{.mesh = &mesh,
                   .light = &defaultLight_.actors,
                   .actor = true,
                   .firstInstance = static_cast<std::uint32_t>(instances.size()),
                   .instanceCount = static_cast<std::uint32_t>(boxes.size())};
    instances.insert(instances.end(), boxes.begin(), boxes.end());
    return out;
}

void Viewport::buildDraws(const Frame& frame, const View& view, bool isSmall) {
    markers_.reset();
    draws_.clear();
    backdrop_.clear();
    std::vector<Instance> instances(1);
    addSky(frame, view, instances);
    GameOrder order(view.camera);
    addRooms(view, order);
    PropDraws props = addGroups(view, instances, order);
    later_ = order.finish();
    props.plants = plantLots(*frame.commands, view);
    addSolids(view, instances);
    if (!view.markers.empty()) {
        const Draw markers = addBoxes(box_, view.markers, instances);
        if (isSmall) {
            markers_ = markers;
            keepMarks(targets_);
            keepMarks(sharp_);
        } else {
            draws_.push_back(markers);
        }
    }
    if (!view.ghosts.empty()) {
        draws_.push_back(addBoxes(ghost_, view.ghosts, instances));
    }
    handles_ = addBoxes(box_, view.handles, instances);
    instances_ = frameData<Instance>(*frame.commands, instances, stratus::BufferUsage::Vertex);
    place_.setDraws(std::move(props), instances_);
}

void Viewport::keepMarks(Targets& targets) const {
    if (!targets.marks) {
        targets.marks = renderTarget(device_, kColorFormat, targets.width, targets.height);
    }
}

void Viewport::writeCameras(stratus::CommandList& commands, const View& view,
                            const CameraView& camera) {
    shared_ = cameraSlice(commands, camera);
    roomShared_.clear();
    for (const unsigned room : view.rooms) {
        roomShared_[room] = cameraSlice(commands, camera.within(view.shift(room)));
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
        commands.setIndexBuffer(draw.mesh->triangles(), draw.mesh->triangleType());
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
        const stratus::TextureHandle image = mesh.image(texture.image);
        commands.setTexture(slot, image ? image : white_.get());
        commands.setSampler(slot, samplers_.of(texture));
    }
}

void Viewport::drawMesh(stratus::CommandList& commands, const Draw& draw, bool translucent,
                        std::uint32_t samples) {
    bool bound = false;
    for (const Batch& batch : draw.mesh->batches()) {
        const bool isHidden =
            batch.shape < kShapeBits && (draw.visibleShapes >> batch.shape & 1U) == 0;
        if (batch.step != 0 || batch.translucent != translucent || isHidden) {
            continue;
        }
        if (!bound) {
            bind(commands, draw);
            bound = true;
        }
        drawBatch(commands, draw, batch, samples, draw.firstInstance, draw.instanceCount);
    }
}

void Viewport::drawBatch(stratus::CommandList& commands, const Draw& draw, const Batch& batch,
                         std::uint32_t samples, std::uint32_t firstInstance,
                         std::uint32_t instanceCount) {
    commands.setPipeline(pipeline(batch, samples));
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
        commands.drawIndexed(count, instanceCount, first, 0, firstInstance);
    } else {
        commands.draw(count, instanceCount, first, firstInstance);
    }
}

void Viewport::drawLater(stratus::CommandList& commands, std::uint32_t samples) {
    const Draw* bound = nullptr;
    for (const LaterDraw& later : later_) {
        const Draw& draw = draws_[later.draw];
        if (std::exchange(bound, &draw) != &draw) {
            bind(commands, draw);
        }
        drawBatch(commands, draw, draw.mesh->batches()[later.batch], samples,
                  draw.firstInstance + later.instance, 1);
    }
    for (const Draw& draw : draws_) {
        if (!draw.isOrdered) {
            drawMesh(commands, draw, true, samples);
        }
    }
}

void Viewport::beginPass(const Frame& frame, const View& view,
                         const stratus::RenderPassDesc& pass) {
    frame.commands->beginRenderPass(pass);
    setArea(*frame.commands, view.area);
}

void Viewport::drawOpen(const Frame& frame, const View& view) {
    stratus::CommandList& commands = *frame.commands;
    stratus::RenderPassDesc pass{.target = finish_.target(),
                                 .depthStencil = targets_.depth.get(),
                                 .clearDepth = 0,
                                 .resolveTarget = finish_.resolved(),
                                 .discardMultisample = !place_.mirrors()};
    beginPass(frame, view, pass);
    place_.drawSky(commands);
    place_.drawWater(commands, WaterPass::Deep);
    place_.draw(commands, Layer::Solid);
    place_.draw(commands, Layer::Decal);
    stratus::TextureHandle behind;
    if (place_.mirrors()) {
        commands.endRenderPass();
        behind = finish_.keepBehind(commands);
        pass.clear = false;
        pass.clearDepthStencil = false;
        pass.discardMultisample = true;
        beginPass(frame, view, pass);
    }
    place_.drawWater(commands, WaterPass::Surface, behind);
    place_.draw(commands, Layer::Blended);
    place_.drawGlass(commands);
    commands.endRenderPass();
    finish_.prepare(commands, bloomOf(view));
}

void Viewport::drawScene(const Frame& frame, const View& view) {
    const Float4 sky = backColor(view);
    const std::uint32_t samples = targets_.samples;
    const bool isFlat = samples == 1;
    beginPass(frame, view,
              {.target = isFlat ? frame.target : targets_.color.get(),
               .clearColor = {sky[0], sky[1], sky[2], 1},
               .depthStencil = targets_.depth.get(),
               .clearDepthStencil = !finishes_,
               .clearDepth = 0,
               .resolveTarget = isFlat ? stratus::TextureHandle{} : frame.target,
               .discardDepthStencil = !markers_,
               .discardMultisample = !isFlat});
    const bool drawsPlace = view.place && !finishes_;
    if (finishes_) {
        finish_.draw(*frame.commands, *view.place, bloomOf(view));
    }
    if (drawsPlace) {
        place_.drawSky(*frame.commands);
        place_.drawWater(*frame.commands, WaterPass::Deep);
    }
    for (const Draw& draw : backdrop_) {
        drawMesh(*frame.commands, draw, false, samples);
    }
    if (drawsPlace) {
        place_.draw(*frame.commands, Layer::Solid);
    }
    for (const Draw& draw : draws_) {
        drawMesh(*frame.commands, draw, false, samples);
    }
    if (drawsPlace) {
        place_.draw(*frame.commands, Layer::Decal);
        place_.drawWater(*frame.commands, WaterPass::Surface);
        place_.draw(*frame.commands, Layer::Blended);
    }
    drawLater(*frame.commands, samples);
    if (drawsPlace) {
        place_.drawGlass(*frame.commands);
    }
    effects_.draw(*frame.commands, shared_);
    if (view.place) {
        place_.drawWeather(*frame.commands);
    }
    frame.commands->endRenderPass();
}

void Viewport::setView(stratus::CommandList& commands, const CameraView& camera, const Area& area) {
    area_ = area;
    shared_ = cameraSlice(commands, camera);
}

void Viewport::drawMarkers(stratus::CommandList& commands, std::uint32_t samples) {
    drawMesh(commands, *markers_, false, samples);
    drawMesh(commands, *markers_, true, samples);
}

PictureCompose::Marks Viewport::drawMarks(const Frame& frame, const Frame& scene, const View& view,
                                          const Area& area) {
    stratus::CommandList& commands = *frame.commands;
    const bool isFlat = targets_.samples == 1;
    beginPass(scene, view,
              {.target = isFlat ? targets_.marks.get() : targets_.color.get(),
               .clearColor = {0, 0, 0, 0},
               .depthStencil = targets_.depth.get(),
               .clearDepthStencil = false,
               .resolveTarget = isFlat ? stratus::TextureHandle{} : targets_.marks.get(),
               .discardDepthStencil = true,
               .discardMultisample = !isFlat});
    drawMarkers(commands, targets_.samples);
    commands.endRenderPass();
    commands.beginRenderPass({.target = sharp_.color.get(),
                              .clearColor = {0, 0, 0, 0},
                              .depthStencil = sharp_.depth.get(),
                              .clearDepth = 0,
                              .resolveTarget = sharp_.marks.get(),
                              .discardDepthStencil = true,
                              .discardMultisample = true});
    setView(commands, view.camera, area);
    setArea(commands, area);
    drawMarkers(commands, kSamples);
    commands.endRenderPass();
    return {.sharp = sharp_.marks.get(), .seen = targets_.marks.get()};
}

void Viewport::drawInside(const Frame& frame, const View& view) {
    const CameraView camera = view.still > 0 ? shaken(view) : view.camera;
    const std::uint32_t samples = targets_.samples;
    seconds_ = view.seconds;
    area_ = view.area;
    writeCameras(*frame.commands, view, camera);
    effects_.setSamples(samples);
    if (finishes_) {
        finish_.resize(frame, view.area, samples);
        finish_.begin(*view.place, view.seconds, view.still > 0);
    }
    if (view.place) {
        PlaceView place{.seconds = view.seconds,
                        .height = view.area.height,
                        .noise = spreadShare(view.still, kGolden),
                        .water = view.water};
        if (finishes_) {
            place.openExposure = finish_.exposure();
        }
        place_.setQuality(view.quality, samples);
        place_.prepare(frame, *view.place, camera, place);
        place_.drawShadows(*frame.commands);
    }
    if (finishes_) {
        drawOpen(frame, view);
    }
    drawScene(frame, view);
}

void Viewport::draw(const Frame& frame, View view) {
    const Area area = wholePixels(view.area, frame);
    const float scale = static_cast<float>(view.scale) / 100;
    view.area = {0, 0, std::max(std::round(area.width * scale), 1.0F),
                 std::max(std::round(area.height * scale), 1.0F)};
    const auto width = static_cast<std::uint32_t>(view.area.width);
    const auto height = static_cast<std::uint32_t>(view.area.height);
    const bool isSmall = view.scale < 100;
    resize(targets_, width, height, std::min(view.quality.samples, device_.maxSamples()), false);
    resize(sharp_, frame.width, frame.height, kSamples, true);
    compose_.resize(width, height);
    lightSlices_.clear();
    effectMoves_ = false;
    rains_ = view.place && view.place->day.rain > 0;
    finishes_ = view.place && view.place->needsFinish();
    updateLights(view);
    updatePoses(frame, view);
    buildDraws(frame, view, isSmall);
    effects_.prepare(frame, view.effects, view.camera);
    stratus::CommandList& commands = *frame.commands;
    if (view.still == 1) {
        compose_.keepFirst(commands);
    }
    const Frame scene{&commands, compose_.scene(), width, height};
    drawInside(scene, view);
    if (view.still > 0) {
        compose_.add(commands, view.still);
    }
    const PictureCompose::Marks marks =
        markers_ ? drawMarks(frame, scene, view, area) : PictureCompose::Marks{};
    const Float4 back = backColor(view);
    commands.beginRenderPass({.target = sharp_.color.get(),
                              .clearColor = {back[0], back[1], back[2], 1},
                              .depthStencil = sharp_.depth.get(),
                              .clearDepth = 0,
                              .resolveTarget = frame.target,
                              .discardDepthStencil = true,
                              .discardMultisample = true});
    setArea(commands, area);
    compose_.draw(commands, area, view.still > 0, marks);
    if (!view.handles.empty()) {
        setView(commands, view.camera, area);
        drawMesh(commands, handles_, false, kSamples);
    }
    commands.endRenderPass();
}

}  // namespace stageforge
