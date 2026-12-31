#include "render/place_layer.hpp"

#include <array>
#include <cmath>
#include <cstddef>

#include "render/pipeline.hpp"
#include "scene/instance.hpp"
#include "scene/lamp_grid.hpp"
#include "shaders/place_frag.hpp"
#include "shaders/place_vert.hpp"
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
constexpr std::uint32_t kLampSlot = 0;
constexpr std::uint32_t kCellSlot = 1;
constexpr std::uint32_t kColorPicture = 0;
constexpr std::uint32_t kGlowPicture = 1;
constexpr std::uint32_t kShadowPicture = 2;
constexpr std::uint32_t kShadowSize = 2048;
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

struct SurfaceData {
    std::array<float, 3> glow{};
    float cut = 0;
};

Float4 packed(const Vec3& v, float w = 0) { return {v.x, v.y, v.z, w}; }
Float4 packed(const Tone& color) { return {color[0], color[1], color[2], 0}; }

Vec3 rowOf(const CameraView& camera, std::size_t row) {
    return {camera.rows[row][0], camera.rows[row][1], camera.rows[row][2]};
}

float focalOf(const CameraView& camera, std::size_t row) {
    return stagekit::length(
        {camera.projection[row], camera.projection[4 + row], camera.projection[8 + row]});
}

Mat4 shadowView(const Vec3& toLight, const Vec3& eye, const Vec3& forward) {
    const Vec3 side = stagekit::normalized(stagekit::cross({0, 0, 1}, toLight));
    const Vec3 up = stagekit::cross(toLight, side);
    const Vec3 flat = stagekit::normalized({forward.x, 0, forward.z});
    const Vec3 center = eye + flat * (kShadowReach * kShadowAhead);
    constexpr float kTexel = 2 * kShadowReach / static_cast<float>(kShadowSize);
    const auto snapped = [&](const Vec3& axis) {
        return std::floor(stagekit::dot(axis, center) / kTexel) * kTexel;
    };
    const std::array<Vec3, 3> axes{side * (1 / kShadowReach), up * (1 / kShadowReach),
                                   toLight * (-0.5F / kShadowDepth)};
    const std::array<float, 3> moves{-snapped(side) / kShadowReach, -snapped(up) / kShadowReach,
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
                               const GpuShader& pixel) {
    constexpr std::array<stratus::VertexBufferLayout, 2> kBuffers{
        {{sizeof(MeshVertex), false}, {sizeof(Instance), true}}};
    constexpr std::array<stratus::VertexAttribute, 5> kAttributes{{
        {0, 0, VertexFormat::Float3, offsetof(MeshVertex, position)},
        {2, 0, VertexFormat::Float4, offsetof(MeshVertex, uvs)},
        {7, 1, VertexFormat::Float4, 0},
        {8, 1, VertexFormat::Float4, 16},
        {9, 1, VertexFormat::Float4, 32},
    }};
    const stratus::PipelineDesc desc{
        .vertex = vertex.get(),
        .fragment = pixel.get(),
        .colorFormat = stratus::TextureFormat::R32F,
        .vertexBuffers = kBuffers,
        .attributes = kAttributes,
        .depthStencil = true,
        .depth = {.test = true, .write = true, .compare = stratus::CompareOp::LessEqual},
        .cull = stratus::CullMode::None,
        .depthFormat = kDepthFormat};
    return {device, device.createPipeline(desc), "pipeline"};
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
      shadow_{shader(device, k_shadow_vert_spv, stratus::ShaderStage::Vertex),
              shader(device, k_shadow_frag_spv, stratus::ShaderStage::Fragment)},
      skyVertex_(shader(device, k_sky_vert_spv, stratus::ShaderStage::Vertex)),
      skyPixel_(shader(device, k_sky_frag_spv, stratus::ShaderStage::Fragment)),
      rainPixel_(shader(device, k_rain_frag_spv, stratus::ShaderStage::Fragment)),
      sky_(screenPipeline(skyPixel_, false)),
      rain_(screenPipeline(rainPixel_, true)),
      shadowPipeline_(makeShadowPipeline(device, shadow_.vertex, shadow_.pixel)),
      repeat_(makeSampler(device, 1, 1)),
      clamp_(makeSampler(device, 0, 0)),
      white_(uploadImage(device, stagekit::Image(1, 1, {255, 255, 255, 255}))),
      shadowDistances_(
          renderTarget(device, stratus::TextureFormat::R32F, kShadowSize, kShadowSize)),
      shadowDepth_(renderTarget(device, kDepthFormat, kShadowSize, kShadowSize)) {}

GpuPipeline PlaceLayer::screenPipeline(const GpuShader& pixel, bool blends) const {
    const stratus::PipelineDesc desc{.vertex = skyVertex_.get(),
                                     .fragment = pixel.get(),
                                     .colorFormat = kColorFormat,
                                     .depthStencil = true,
                                     .blend = {.enabled = blends},
                                     .depthFormat = kDepthFormat,
                                     .samples = kSamples};
    return {device_, device_.createPipeline(desc), "pipeline"};
}

stratus::PipelineHandle PlaceLayer::surfacePipeline(const RenderState& state) {
    GpuPipeline& pipeline = surfaces_[state];
    if (!pipeline) {
        pipeline = makePipeline(device_, {surface_.vertex.get(), surface_.pixel.get()}, state);
    }
    return pipeline.get();
}

void PlaceLayer::prepare(const Frame& frame, const PlaceLight& light, const CameraView& camera,
                         float seconds) {
    const DayLight& day = light.day;
    const LampGrid grid(light.lamps, camera.eye);
    const Vec3 forward = rowOf(camera, 2) * -1.0F;
    isLit_ = day.light[0] + day.light[1] + day.light[2] > 0 && day.toLight.y > 0;
    rains_ = day.rain > 0;
    const FrameData data{.viewProjection = camera.projection,
                         .shadowProjection = shadowView(day.toLight, camera.eye, forward),
                         .right = packed(rowOf(camera, 0) * (1 / focalOf(camera, 0))),
                         .up = packed(rowOf(camera, 1) * (1 / focalOf(camera, 1))),
                         .forward = packed(forward),
                         .eye = packed(camera.eye, day.exposure),
                         .toSun = packed(day.toSun, seconds),
                         .toLight = packed(day.toLight),
                         .light = packed(day.light),
                         .zenith = packed(day.zenith),
                         .horizon = packed(day.horizon),
                         .above = packed(day.above),
                         .below = packed(day.below),
                         .fog = {day.fog, day.fogHeight, day.fogFade, day.hour},
                         .weather = {day.clouds, day.rain, day.stars,
                                     2 * kShadowReach / static_cast<float>(kShadowSize)},
                         .grid = {grid.corner[0], grid.corner[1], LampGrid::kCell, 0}};
    stratus::CommandList& commands = *frame.commands;
    frame_ = frameData<FrameData>(commands, {&data, 1}, stratus::BufferUsage::Uniform);
    lamps_ = frameData<GridLamp>(commands, grid.lamps, stratus::BufferUsage::Storage);
    cells_ = frameData<std::uint32_t>(commands, grid.cells, stratus::BufferUsage::Storage);
}

void PlaceLayer::bindFrame(stratus::CommandList& commands) const {
    commands.setUniformBuffer(kFrameSlot, frame_.buffer, frame_.offset);
}

void PlaceLayer::bindMesh(stratus::CommandList& commands, const PropDraw& draw) const {
    commands.setVertexBuffer(0, draw.mesh->vertices());
    commands.setVertexBuffer(1, instances_.buffer, instances_.offset);
    commands.setIndexBuffer(draw.mesh->triangles(), stratus::IndexType::Uint32);
}

void PlaceLayer::setPicture(stratus::CommandList& commands, std::uint32_t slot, const Mesh& mesh,
                            const TextureRef& texture) const {
    const stratus::TextureHandle image = mesh.image(texture);
    commands.setTexture(slot, image ? image : white_.get());
    commands.setSampler(slot, repeat_.get());
}

void PlaceLayer::drawBatch(stratus::CommandList& commands, const PropDraw& draw, const Batch& batch,
                           std::uint32_t instances) {
    const SurfaceData data{batch.glow, batch.cut};
    commands.setConstants(std::as_bytes(std::span(&data, 1)));
    commands.drawIndexed(static_cast<std::uint32_t>(batch.count), instances,
                         static_cast<std::uint32_t>(batch.first), 0, draw.firstInstance);
}

void PlaceLayer::drawCaster(stratus::CommandList& commands, const PropDraw& draw) const {
    Batch solid;
    for (const Batch& batch : draw.mesh->batches()) {
        if (batch.translucent) {
            continue;
        }
        if (batch.cut == 0 && solid.first + solid.count == batch.first) {
            solid.count += batch.count;
            continue;
        }
        setPicture(commands, kColorPicture, *draw.mesh, batch.textures[0]);
        drawBatch(commands, draw, batch, draw.casterCount);
    }
    if (solid.count > 0) {
        setPicture(commands, kColorPicture, *draw.mesh, {});
        drawBatch(commands, draw, solid, draw.casterCount);
    }
}

void PlaceLayer::drawShadows(stratus::CommandList& commands) {
    commands.beginRenderPass({.target = shadowDistances_.get(),
                              .clearColor = {1, 1, 1, 1},
                              .depthStencil = shadowDepth_.get(),
                              .clearDepth = 1});
    if (isLit_) {
        constexpr auto kSize = static_cast<float>(kShadowSize);
        commands.setViewport({0, 0, kSize, kSize, 0, 1});
        commands.setScissor({0, 0, kShadowSize, kShadowSize});
        commands.setPipeline(shadowPipeline_.get());
        bindFrame(commands);
        for (const PropDraw& draw : draws_) {
            if (draw.casterCount == 0 || draw.mesh->batches().empty()) {
                continue;
            }
            bindMesh(commands, draw);
            drawCaster(commands, draw);
        }
    }
    commands.endRenderPass();
}

void PlaceLayer::drawSky(stratus::CommandList& commands) const {
    commands.setPipeline(sky_.get());
    bindFrame(commands);
    commands.draw(3);
}

void PlaceLayer::drawWeather(stratus::CommandList& commands) const {
    if (rains_) {
        commands.setPipeline(rain_.get());
        bindFrame(commands);
        commands.draw(3);
    }
}

void PlaceLayer::draw(stratus::CommandList& commands, bool translucent) {
    for (const PropDraw& draw : draws_) {
        bool bound = false;
        for (const Batch& batch : draw.mesh->batches()) {
            if (batch.translucent != translucent) {
                continue;
            }
            commands.setPipeline(surfacePipeline(batch.state));
            if (!bound) {
                bindFrame(commands);
                bindMesh(commands, draw);
                commands.setBuffer(kLampSlot, lamps_.buffer, lamps_.offset);
                commands.setBuffer(kCellSlot, cells_.buffer, cells_.offset);
                commands.setTexture(kShadowPicture, shadowDistances_.get());
                commands.setSampler(kShadowPicture, clamp_.get());
                bound = true;
            }
            setPicture(commands, kColorPicture, *draw.mesh, batch.textures[0]);
            setPicture(commands, kGlowPicture, *draw.mesh, batch.textures[1]);
            drawBatch(commands, draw, batch, draw.instanceCount);
        }
    }
}

}  // namespace stageforge
