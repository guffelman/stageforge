#include "render/place_layer.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>

#include "render/layer_rules.hpp"
#include "render/pipeline.hpp"
#include "scene/instance.hpp"
#include "scene/lamp_grid.hpp"
#include "scene/near_air.hpp"
#include "shaders/layered_frag.hpp"
#include "shaders/layered_vert.hpp"
#include "shaders/place_frag.hpp"
#include "shaders/place_vert.hpp"
#include "shaders/plant_vert.hpp"
#include "shaders/rain_frag.hpp"
#include "shaders/shadow_frag.hpp"
#include "shaders/shadow_vert.hpp"
#include "shaders/sky_frag.hpp"
#include "shaders/sky_vert.hpp"

namespace stageforge {
namespace {

using stagekit::Tone;
using stagekit::Vec3;
using stratus::VertexFormat;

constexpr std::uint32_t kFrameSlot = 0;
constexpr std::uint32_t kPatchSlot = 1;
constexpr std::uint32_t kLampSlot = 0;
constexpr std::uint32_t kCellSlot = 1;
constexpr std::uint32_t kRuleSlot = 2;
constexpr std::uint32_t kDomeSlot = 3;
constexpr std::array kPictures{slot::kColor,   slot::kGlow, slot::kNormal,
                               slot::kSurface, slot::kMask, slot::kPalette};
constexpr std::uint32_t kLayerShadow = kMostLayerPictures;
constexpr std::uint32_t kPlainDirt = 7;
constexpr std::uint32_t kPlainHeight = 8;
constexpr std::uint32_t kWaterShadow = 0;
constexpr std::uint32_t kWaterBehind = 1;
constexpr std::uint32_t kRepeatSampler = 0;
constexpr std::uint32_t kShadowSampler = 1;
constexpr std::uint32_t kIsStrand = 1;
constexpr std::uint32_t kHasNormals = 2;
constexpr std::uint32_t kHasSurface = 4;
constexpr std::uint32_t kHasPalette = 8;
constexpr std::uint32_t kFadesByCorner = 16;
constexpr std::uint32_t kChannelShift = 5;
constexpr std::uint32_t kIsSolid = 128;
constexpr std::uint32_t kHasDirt = 256;
constexpr std::uint32_t kDirtOverlays = 512;
constexpr std::uint32_t kDirtBySecond = 1024;
constexpr std::uint32_t kDirtClamps = 2048;
constexpr std::uint32_t kDirtSetShift = 12;
constexpr std::uint32_t kLeafWholeWhenSmall = 1U << 14;
constexpr std::uint32_t kHasHeight = 1U << 15;
constexpr std::uint32_t kHeightUsesAlpha = 1U << 16;
constexpr std::uint32_t kHeightClamps = 1U << 17;
constexpr std::uint32_t kHeightChannelShift = 18;
constexpr std::uint32_t kHeightSetShift = 20;
constexpr float kShadowDepth = 80000;

struct FrameData {
    Mat4 viewProjection{};
    Mat4 shadowProjection{};
    Float4 right{};
    Float4 up{};
    Float4 forward{};
    Float4 eye{};
    Float4 toSun{};
    Float4 toLight{};
    Float4 light{};
    Float4 zenith{};
    Float4 horizon{};
    Float4 above{};
    Float4 below{};
    Float4 fog{};
    Float4 weather{};
    Float4 grid{};
};

constexpr float kNoLimit = std::numeric_limits<float>::max();

struct SurfaceData {
    std::array<float, 3> glow{};
    float cut = 0;
    float rough = 1;
    float metal = 0;
    std::uint32_t kind = 0;
    std::uint32_t marks = 0;
    float strength = 1;
    float power = 1;
    std::uint32_t rule = 0;
    float recolorAmount = 0;
    float recolorScale = 1;
    float recolorMasked = 0;
    StepBands bands;
    float steepness = 0;
    std::array<float, 4> leafCut{};
    float recolorBrightest = kNoLimit;
    std::array<float, 4> dirtPlace{1, 1, 0, 0};
    float dirtStrength = 0;
    float dirtSlope = 1;
    float dirtBase = 0;
};

std::optional<std::size_t> dirtPicture(const Batch& batch) {
    return batch.dirt ? std::optional(batch.dirt->picture.picture) : std::nullopt;
}

std::uint32_t dirtMarks(const stagekit::SurfaceDirt& dirt) {
    return kHasDirt | (dirt.way == stagekit::DirtWay::Overlay ? kDirtOverlays : 0U) |
           (dirt.share == stagekit::DirtShare::SecondGreen ? kDirtBySecond : 0U) |
           (dirt.picture.clamps ? kDirtClamps : 0U) |
           static_cast<std::uint32_t>(dirt.picture.uv.set) << kDirtSetShift;
}

std::uint32_t heightMarks(const stagekit::FadeHeight& height) {
    return kHasHeight | (height.usesColorAlpha ? kHeightUsesAlpha : 0U) |
           (height.picture.clamps ? kHeightClamps : 0U) |
           static_cast<std::uint32_t>(height.channel & 3U) << kHeightChannelShift |
           static_cast<std::uint32_t>(height.picture.uv.set) << kHeightSetShift;
}

SurfaceData surfaceOf(const Batch& batch, const StepBands& bands) {
    const PropFinish& finish = batch.finish;
    const auto mark = [&](std::size_t slot, std::uint32_t bit) {
        return batch.textures[slot].image ? bit : 0U;
    };
    SurfaceData out{.glow = batch.glow,
                    .cut = batch.cut,
                    .rough = finish.rough,
                    .metal = finish.metal,
                    .kind = static_cast<std::uint32_t>(finish.kind),
                    .marks = (finish.isStrand ? kIsStrand : 0U) |
                             (finish.layer == Layer::Solid ? kIsSolid : 0U) |
                             (finish.fadesByCorner ? kFadesByCorner : 0U) |
                             (batch.leafCut.wholeWhenSmall ? kLeafWholeWhenSmall : 0U) |
                             mark(slot::kNormal, kHasNormals) | mark(slot::kSurface, kHasSurface) |
                             mark(slot::kPalette, kHasPalette) |
                             static_cast<std::uint32_t>(finish.paletteChannel) << kChannelShift,
                    .strength = batch.fade.strength,
                    .power = batch.fade.power,
                    .rule = batch.layerRule,
                    .recolorAmount = batch.recolor.amount,
                    .recolorScale = batch.recolor.scale,
                    .recolorMasked = batch.recolor.masked,
                    .bands = bands,
                    .steepness = batch.fade.steepness,
                    .leafCut = {batch.leafCut.lowest, batch.leafCut.strength, batch.leafCut.edge,
                                batch.leafCut.edgePower},
                    .recolorBrightest = batch.recolor.brightest.value_or(kNoLimit)};
    if (batch.fade.height) {
        out.marks |= heightMarks(*batch.fade.height);
    }
    if (batch.dirt) {
        out.marks |= dirtMarks(*batch.dirt);
        out.dirtPlace = placeOf(batch.dirt->picture.uv);
        const stagekit::SurfaceDirt& dirt = *batch.dirt;
        out.dirtStrength = dirt.contrast ? dirt.strength : dirt.strength * dirt.level;
        out.dirtSlope = dirt.contrast.value_or(1);
        out.dirtBase = dirt.contrast ? (dirt.level - 1) * *dirt.contrast : 0;
    }
    return out;
}

Float4 packed(const Vec3& v, float w = 0) { return {v.x, v.y, v.z, w}; }
Float4 packed(const Tone& color, float last = 0) { return {color[0], color[1], color[2], last}; }

Vec3 rowOf(const CameraView& camera, std::size_t row) {
    return {camera.rows[row][0], camera.rows[row][1], camera.rows[row][2]};
}

float focalOf(const CameraView& camera, std::size_t row) {
    return stagekit::length(
        {camera.projection[row], camera.projection[4 + row], camera.projection[8 + row]});
}

Mat4 shadowView(const Vec3& toLight, const Vec3& eye, const Vec3& forward, float reach,
                float texel) {
    const Vec3 side = stagekit::normalized(stagekit::cross({0, 0, 1}, toLight));
    const Vec3 up = stagekit::cross(toLight, side);
    const Vec3 flat = stagekit::normalized({forward.x, 0, forward.z});
    const Vec3 center = eye + flat * (reach * kShadowAhead);
    const auto snapped = [&](const Vec3& axis) {
        return std::floor(stagekit::dot(axis, center) / texel) * texel;
    };
    const std::array<Vec3, 3> axes{side * (1 / reach), up * (1 / reach),
                                   toLight * (-0.5F / kShadowDepth)};
    const std::array<float, 3> moves{-snapped(side) / reach, -snapped(up) / reach,
                                     0.5F + stagekit::dot(toLight, center) * 0.5F / kShadowDepth};
    Mat4 out{};
    for (std::size_t row = 0; row < axes.size(); ++row) {
        out[row] = axes[row].x;
        out[4 + row] = axes[row].y;
        out[8 + row] = axes[row].z;
        out[12 + row] = moves[row];
    }
    out[15] = 1;
    return out;
}

GpuPipeline makeShadowPipeline(stratus::Device& device, const GpuShader& vertex,
                               const GpuShader& pixel, Corners corners) {
    const bool isSlim = corners == Corners::Slim;
    const std::array<stratus::VertexBufferLayout, 2> buffers{
        {{static_cast<std::uint32_t>(vertexBytes(corners)), false}, {sizeof(Instance), true}}};
    const std::uint32_t uv = isSlim ? offsetof(SlimVertex, uv) : offsetof(MeshVertex, uvs);
    const std::array<stratus::VertexAttribute, 5> attributes{{
        {0, 0, VertexFormat::Float3, offsetof(MeshVertex, position)},
        {2, 0, VertexFormat::Float2, uv},
        {7, 1, VertexFormat::Float4, 0},
        {8, 1, VertexFormat::Float4, 16},
        {9, 1, VertexFormat::Float4, 32},
    }};
    const stratus::PipelineDesc desc{
        .vertex = vertex.get(),
        .fragment = pixel.get(),
        .colorFormat = stratus::TextureFormat::R32F,
        .vertexBuffers = buffers,
        .attributes = attributes,
        .depthStencil = true,
        .depth = {.test = true, .write = true, .compare = stratus::CompareOp::LessEqual},
        .cull = stratus::CullMode::None,
        .depthFormat = kDepthFormat};
    return {device, device.createPipeline(desc), "pipeline"};
}

GpuTexture blank(stratus::Device& device, const stagekit::Color& color) {
    return uploadImage(device, stagekit::Image(1, 1, color));
}

template <std::size_t Size>
GpuShader shader(stratus::Device& device, const unsigned char (&code)[Size],
                 stratus::ShaderStage stage) {
    return makeShader(device, std::as_bytes(std::span(code)), stage);
}

}  // namespace

PlaceLayer::PlaceLayer(stratus::Device& device)
    : device_(device),
      surface_{shader(device, k_place_vert_spv, stratus::ShaderStage::Vertex),
               shader(device, k_place_frag_spv, stratus::ShaderStage::Fragment)},
      layered_{shader(device, k_layered_vert_spv, stratus::ShaderStage::Vertex),
               shader(device, k_layered_frag_spv, stratus::ShaderStage::Fragment)},
      shadow_{shader(device, k_shadow_vert_spv, stratus::ShaderStage::Vertex),
              shader(device, k_shadow_frag_spv, stratus::ShaderStage::Fragment)},
      plantVertex_(shader(device, k_plant_vert_spv, stratus::ShaderStage::Vertex)),
      skyVertex_(shader(device, k_sky_vert_spv, stratus::ShaderStage::Vertex)),
      skyPixel_(shader(device, k_sky_frag_spv, stratus::ShaderStage::Fragment)),
      rainPixel_(shader(device, k_rain_frag_spv, stratus::ShaderStage::Fragment)),
      shadowPipeline_(makeShadowPipeline(device, shadow_.vertex, shadow_.pixel, Corners::Full)),
      slimShadowPipeline_(makeShadowPipeline(device, shadow_.vertex, shadow_.pixel, Corners::Slim)),
      repeat_(makeSampler(device, 1, 1)),
      clamp_(makeSampler(device, 0, 0)),
      wraps_(device),
      blanks_{blank(device, {255, 255, 255, 255}), blank(device, {128, 128, 255, 255}),
              blank(device, {0, 0, 0, 0}), blank(device, {0, 255, 0, 255}),
              blank(device, {0, 255, 255, 255})},
      water_(device) {}

void PlaceLayer::setQuality(const QualityStep& step, std::uint32_t samples) {
    if (samples_ != samples) {
        samples_ = samples;
        sky_ = screenPipeline(skyPixel_, false, kColorFormat);
        openSky_ = screenPipeline(skyPixel_, false, kOpenFormat);
        rain_ = screenPipeline(rainPixel_, true, kColorFormat);
        surfaces_.clear();
    }
    shadowReach_ = step.shadowReach;
    mirrorSteps_ = step.mirrorSteps;
    if (!shadowDepth_ || shadowSize_ != step.shadowSize) {
        shadowSize_ = step.shadowSize;
        const std::uint32_t size = std::max(shadowSize_, 1U);
        shadowDistances_ = renderTarget(device_, stratus::TextureFormat::R32F, size, size);
        shadowDepth_ = renderTarget(device_, kDepthFormat, size, size);
    }
}

GpuPipeline PlaceLayer::screenPipeline(const GpuShader& pixel, bool blends,
                                       stratus::TextureFormat color) const {
    const stratus::PipelineDesc desc{.vertex = skyVertex_.get(),
                                     .fragment = pixel.get(),
                                     .colorFormat = color,
                                     .depthStencil = true,
                                     .blend = {.enabled = blends},
                                     .depthFormat = kDepthFormat,
                                     .samples = samples_};
    return {device_, device_.createPipeline(desc), "pipeline"};
}

stratus::PipelineHandle PlaceLayer::surfacePipeline(const Mesh& mesh, const Batch& batch,
                                                    Copies copies) {
    const bool isLayered = batch.layers.has_value();
    const MeshInputs inputs{copies, mesh.cornersOf(batch)};
    GpuPipeline& pipeline = surfaces_[{batch.state, isLayered, isOpen_, samples_, inputs}];
    if (!pipeline) {
        const Shader& shaders = isLayered ? layered_ : surface_;
        const GpuShader& vertex = copies == Copies::Plants ? plantVertex_ : shaders.vertex;
        pipeline = makePipeline(device_, {vertex.get(), shaders.pixel.get()}, batch.state, samples_,
                                isOpen_ ? kOpenFormat : kColorFormat, inputs);
    }
    return pipeline.get();
}

void PlaceLayer::prepare(const Frame& frame, const PlaceLight& light, const CameraView& camera,
                         const PlaceView& view) {
    const DayLight& day = light.day;
    LampGrid grid(light.lamps, camera.eye);
    const auto nearFirst = static_cast<float>(grid.cells.size());
    if (light.air != nullptr) {
        const std::vector<std::uint32_t> near =
            nearAirWords(*light.air, day, camera.eye.y / stagekit::kUnitsPerMeter);
        grid.cells.insert(grid.cells.end(), near.begin(), near.end());
    }
    isOpen_ = view.openExposure.has_value();
    water_.prepare(view.water, camera, samples_, isOpen_ ? kOpenFormat : kColorFormat);
    const Vec3 forward = rowOf(camera, 2) * -1.0F;
    isLit_ = day.light[0] + day.light[1] + day.light[2] > 0 && day.toLight.y > 0;
    rains_ = day.rain > 0;
    const float reach = std::max(shadowReach_, 1.0F);
    const float texel = 2 * reach / static_cast<float>(std::max(shadowSize_, 1U));
    const FrameData data{
        .viewProjection = camera.projection,
        .shadowProjection = shadowView(day.toLight, camera.eye, forward, reach, texel),
        .right = packed(rowOf(camera, 0) * (1 / focalOf(camera, 0)), view.noise),
        .up = packed(rowOf(camera, 1) * (1 / focalOf(camera, 1)), static_cast<float>(samples_)),
        .forward = packed(forward, day.nearAir ? nearFirst : 0.0F),
        .eye = packed(camera.eye, view.openExposure.value_or(day.exposure)),
        .toSun = packed(day.toSun, view.seconds),
        .toLight = packed(day.toLight, isOpen_ ? 1.0F : 0.0F),
        .light = packed(day.light),
        .zenith = packed(day.zenith),
        .horizon = packed(day.horizon, mirrors() ? static_cast<float>(mirrorSteps_) : 0.0F),
        .above = packed(day.above, light.air != nullptr ? 1.0F : 0.0F),
        .below = packed(day.below, water_.hasWater() ? 1.0F : 0.0F),
        .fog = {day.fog, day.fogHeight, day.fogFade, day.hour},
        .weather = {day.clouds, day.rain, day.stars, texel},
        .grid = {grid.corner[0], grid.corner[1], LampGrid::kCell,
                 2 / (focalOf(camera, 1) * view.height)}};
    stratus::CommandList& commands = *frame.commands;
    frame_ = frameData<FrameData>(commands, {&data, 1}, stratus::BufferUsage::Uniform);
    lamps_ = frameData<GridLamp>(commands, grid.lamps, stratus::BufferUsage::Storage);
    cells_ = frameData<std::uint32_t>(commands, grid.cells, stratus::BufferUsage::Storage);
    writeTones(commands, light);
}

void PlaceLayer::writeTones(stratus::CommandList& commands, const PlaceLight& light) {
    const bool isNew = dome_.look(light);
    if (!water_.hasWater()) {
        waterTones_ = {};
        domeTones_ = frameData<Float4>(commands, dome_.tones(), stratus::BufferUsage::Storage);
        return;
    }
    if (isNew || water_.isChanged() || !waterTones_) {
        std::vector<Float4> tones = dome_.tones();
        tones.resize(SkyDome::kTones);
        tones.insert(tones.end(), water_.cells().begin(), water_.cells().end());
        waterTones_ = makeBuffer<Float4>(device_, tones, stratus::BufferUsage::Storage);
    }
    domeTones_ = {waterTones_.get()};
}

void PlaceLayer::bindFrame(stratus::CommandList& commands) const {
    commands.setUniformBuffer(kFrameSlot, frame_.buffer, frame_.offset);
}

void PlaceLayer::bindSurfaces(stratus::CommandList& commands) const {
    bindFrame(commands);
    commands.setBuffer(kLampSlot, lamps_.buffer, lamps_.offset);
    commands.setBuffer(kCellSlot, cells_.buffer, cells_.offset);
    commands.setBuffer(kDomeSlot, domeTones_.buffer, domeTones_.offset);
}

void PlaceLayer::bindMesh(stratus::CommandList& commands, const Mesh& mesh, Corners corners) const {
    commands.setVertexBuffer(0, mesh.vertices(corners));
    commands.setVertexBuffer(1, instances_.buffer, instances_.offset);
    commands.setIndexBuffer(mesh.triangles(), mesh.triangleType());
}

void PlaceLayer::setPicture(stratus::CommandList& commands, std::uint32_t slot, const Mesh& mesh,
                            std::optional<std::size_t> picture, Blank blank) const {
    const stratus::TextureHandle image = mesh.image(picture);
    commands.setTexture(slot, image ? image : blanks_[static_cast<std::size_t>(blank)].get());
}

void PlaceLayer::bindPlain(stratus::CommandList& commands, const Mesh& mesh,
                           const Batch& batch) const {
    const std::optional<std::size_t> glow = batch.textures[slot::kGlow].image;
    const auto blankOf = [&](std::size_t slot) {
        switch (slot) {
            case slot::kNormal: return Blank::Flat;
            case slot::kSurface: return Blank::Matte;
            case slot::kGlow: return glow ? Blank::Clear : Blank::White;
            default: return Blank::White;
        }
    };
    for (const std::size_t slot : kPictures) {
        setPicture(commands, static_cast<std::uint32_t>(slot), mesh, batch.textures[slot].image,
                   blankOf(slot));
        commands.setSampler(static_cast<std::uint32_t>(slot), wraps_.of(batch.textures[slot]));
    }
    setPicture(commands, kPlainDirt, mesh, dirtPicture(batch), Blank::Clear);
    if (batch.fade.height) {
        setPicture(commands, kPlainHeight, mesh, batch.fade.height->picture.picture);
        commands.setBuffer(kRuleSlot, mesh.layerRules(), 0);
    } else {
        setPicture(commands, kPlainHeight, mesh, {});
    }
    commands.setTexture(slot::kShadow, shadowDistances_.get());
    commands.setSampler(slot::kShadow, clamp_.get());
}

void PlaceLayer::bindLayers(stratus::CommandList& commands, const Mesh& mesh,
                            const Batch& batch) const {
    const std::vector<std::size_t>& images = batch.layerImages;
    for (std::uint32_t at = 0; at < kMostLayerPictures; ++at) {
        setPicture(commands, at, mesh,
                   at < images.size() ? std::optional(images[at]) : std::nullopt);
    }
    commands.setTexture(kLayerShadow, shadowDistances_.get());
    commands.setSampler(kRepeatSampler, repeat_.get());
    commands.setSampler(kShadowSampler, clamp_.get());
    commands.setBuffer(kRuleSlot, mesh.layerRules(), 0);
}

void PlaceLayer::bindPictures(stratus::CommandList& commands, const Mesh& mesh,
                              const Batch& batch) const {
    if (batch.layers) {
        bindLayers(commands, mesh, batch);
    } else {
        bindPlain(commands, mesh, batch);
    }
}

void PlaceLayer::drawBatch(stratus::CommandList& commands, const Batch& batch,
                           const StepBands& bands, std::uint32_t firstInstance,
                           std::uint32_t instances) {
    const SurfaceData data = surfaceOf(batch, bands);
    commands.setConstants(std::as_bytes(std::span(&data, 1)));
    commands.drawIndexed(static_cast<std::uint32_t>(batch.count), instances,
                         static_cast<std::uint32_t>(batch.first), batch.firstVertex, firstInstance);
}

void PlaceLayer::drawCaster(stratus::CommandList& commands, const PropDraw& draw) const {
    for (const Corners corners : {Corners::Slim, Corners::Full}) {
        if (!draw.mesh->vertices(corners)) {
            continue;
        }
        commands.setPipeline(corners == Corners::Slim ? slimShadowPipeline_.get()
                                                      : shadowPipeline_.get());
        bindFrame(commands);
        bindMesh(commands, *draw.mesh, corners);
        commands.setSampler(slot::kColor, repeat_.get());
        drawCaster(commands, draw, corners);
    }
}

void PlaceLayer::drawCaster(stratus::CommandList& commands, const PropDraw& draw,
                            Corners corners) const {
    Batch solid;
    for (const Batch& batch : draw.mesh->batches()) {
        if (batch.step != draw.step || batch.finish.layer != Layer::Solid ||
            batch.finish.isStrand || draw.mesh->cornersOf(batch) != corners) {
            continue;
        }
        if (batch.cut == 0 && solid.first + solid.count == batch.first &&
            solid.firstVertex == batch.firstVertex) {
            solid.count += batch.count;
            continue;
        }
        setPicture(commands, slot::kColor, *draw.mesh, batch.textures[slot::kColor].image);
        drawBatch(commands, batch, draw.bands, draw.firstInstance, draw.casterCount);
    }
    if (solid.count > 0) {
        setPicture(commands, slot::kColor, *draw.mesh, {});
        drawBatch(commands, solid, draw.bands, draw.firstInstance, draw.casterCount);
    }
}

void PlaceLayer::drawShadows(stratus::CommandList& commands) {
    const DrawGroup group(commands, "shadows");
    commands.beginRenderPass({.target = shadowDistances_.get(),
                              .clearColor = {1, 1, 1, 1},
                              .depthStencil = shadowDepth_.get(),
                              .clearDepth = 1});
    if (isLit_ && shadowSize_ > 0) {
        const auto size = static_cast<float>(shadowSize_);
        commands.setViewport({0, 0, size, size, 0, 1});
        commands.setScissor({0, 0, shadowSize_, shadowSize_});
        for (const PropDraw& draw : draws_.props) {
            if (draw.casterCount == 0 || draw.mesh->batches().empty()) {
                continue;
            }
            drawCaster(commands, draw);
        }
    }
    commands.endRenderPass();
}

void PlaceLayer::drawSky(stratus::CommandList& commands) const {
    const DrawGroup group(commands, "sky");
    commands.setPipeline(isOpen_ ? openSky_.get() : sky_.get());
    bindFrame(commands);
    commands.setBuffer(kDomeSlot, domeTones_.buffer, domeTones_.offset);
    commands.draw(3);
}

void PlaceLayer::drawWeather(stratus::CommandList& commands) const {
    if (rains_) {
        const DrawGroup group(commands, "rain");
        commands.setPipeline(rain_.get());
        bindFrame(commands);
        commands.draw(3);
    }
}

void PlaceLayer::draw(stratus::CommandList& commands, Layer layer) {
    const DrawGroup group(commands, "world");
    for (const PropDraw& draw : draws_.props) {
        std::optional<Corners> bound;
        for (const Batch& batch : draw.mesh->batches()) {
            if (batch.step != draw.step || batch.finish.layer != layer) {
                continue;
            }
            commands.setPipeline(surfacePipeline(*draw.mesh, batch));
            const Corners corners = draw.mesh->cornersOf(batch);
            if (!bound) {
                bindSurfaces(commands);
            }
            if (bound != corners) {
                bindMesh(commands, *draw.mesh, corners);
                bound = corners;
            }
            bindPictures(commands, *draw.mesh, batch);
            drawBatch(commands, batch, draw.bands, draw.firstInstance, draw.instanceCount);
        }
    }
    drawPlants(commands, layer);
}

void PlaceLayer::drawWater(stratus::CommandList& commands, WaterPass pass,
                           stratus::TextureHandle behind) const {
    if (!water_.isSeen()) {
        return;
    }
    const DrawGroup group(commands, "water");
    commands.setPipeline(water_.pipeline(pass));
    bindSurfaces(commands);
    commands.setTexture(kWaterShadow, shadowDistances_.get());
    commands.setSampler(kWaterShadow, clamp_.get());
    commands.setTexture(kWaterBehind,
                        behind ? behind : blanks_[static_cast<std::size_t>(Blank::Clear)].get());
    commands.setSampler(kWaterBehind, clamp_.get());
    water_.draw(commands, pass);
}

void PlaceLayer::drawPlants(stratus::CommandList& commands, Layer layer) {
    const DrawGroup group(commands, "plants");
    for (const PlantLot& lot : draws_.plants) {
        for (const Batch& batch : lot.mesh->batches()) {
            if (batch.step != 0 || batch.finish.layer != layer || batch.layers) {
                continue;
            }
            commands.setPipeline(surfacePipeline(*lot.mesh, batch, Copies::Plants));
            bindSurfaces(commands);
            commands.setUniformBuffer(kPatchSlot, lot.patch.buffer, lot.patch.offset);
            commands.setVertexBuffer(0, lot.mesh->vertices(lot.mesh->cornersOf(batch)));
            commands.setVertexBuffer(1, lot.pieces);
            commands.setIndexBuffer(lot.mesh->triangles(), lot.mesh->triangleType());
            bindPlain(commands, *lot.mesh, batch);
            drawBatch(commands, batch, {}, lot.first, lot.count);
        }
    }
}

void PlaceLayer::drawGlass(stratus::CommandList& commands) {
    const DrawGroup group(commands, "glass");
    drawPlants(commands, Layer::Glass);
    for (const GlassDraw& draw : draws_.glass) {
        const Batch& batch = draw.mesh->batches()[draw.batch];
        commands.setPipeline(surfacePipeline(*draw.mesh, batch));
        bindSurfaces(commands);
        bindMesh(commands, *draw.mesh, draw.mesh->cornersOf(batch));
        bindPictures(commands, *draw.mesh, batch);
        drawBatch(commands, batch, draw.bands, draw.firstInstance, draw.instanceCount);
    }
}

}  // namespace stageforge
