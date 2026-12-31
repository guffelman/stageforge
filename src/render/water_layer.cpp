#include "render/water_layer.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <ranges>

#include "shaders/water_deep_frag.hpp"
#include "shaders/water_frag.hpp"
#include "shaders/water_vert.hpp"
#include "world/world_info.hpp"

namespace stageforge {
namespace {

constexpr std::array<stratus::VertexBufferLayout, 1> kBuffers{
    {{sizeof(std::array<float, 3>), false}}};
constexpr std::array<stratus::VertexAttribute, 1> kAttributes{
    {{0, 0, stratus::VertexFormat::Float3, 0}}};

}  // namespace

WaterLayer::WaterLayer(stratus::Device& device)
    : device_(device),
      vertex_(makeShader(device, std::as_bytes(std::span(k_water_vert_spv)),
                         stratus::ShaderStage::Vertex)),
      deepPixel_(makeShader(device, std::as_bytes(std::span(k_water_deep_frag_spv)),
                            stratus::ShaderStage::Fragment)),
      surfacePixel_(makeShader(device, std::as_bytes(std::span(k_water_frag_spv)),
                               stratus::ShaderStage::Fragment)) {}

GpuPipeline WaterLayer::makePipeline(const GpuShader& pixel, bool isSurface) const {
    const stratus::PipelineDesc desc{
        .vertex = vertex_.get(),
        .fragment = pixel.get(),
        .colorFormat = color_,
        .vertexBuffers = kBuffers,
        .attributes = kAttributes,
        .depthStencil = true,
        .blend = {.enabled = isSurface,
                  .srcAlpha = stratus::BlendFactor::Zero,
                  .dstAlpha = stratus::BlendFactor::One},
        .depth = {.test = isSurface, .write = isSurface, .compare = stratus::CompareOp::Greater},
        .cull = stratus::CullMode::None,
        .depthFormat = kDepthFormat,
        .samples = samples_};
    return {device_, device_.createPipeline(desc), "pipeline"};
}

void WaterLayer::prepare(const WaterView& view, const CameraView& camera, std::uint32_t samples,
                         stratus::TextureFormat color) {
    isChanged_ = map_.look(view.world, camera.eye + view.origin, view.origin);
    if (world_ != view.world) {
        world_ = view.world;
        sheets_ = world_ ? sheetsOf(world_->waters) : WaterSheets{};
        corners_ = makeBuffer<std::array<float, 3>>(device_, sheets_.corners,
                                                    stratus::BufferUsage::Vertex);
        sheets_.corners = {};
    }
    seen_.clear();
    if (!hasWater()) {
        return;
    }
    if (samples_ != samples || color_ != color || !surface_) {
        samples_ = samples;
        color_ = color;
        deep_ = makePipeline(deepPixel_, false);
        surface_ = makePipeline(surfacePixel_, true);
    }
    origin_ = view.origin;
    findSeen(camera);
}

void WaterLayer::findSeen(const CameraView& camera) {
    for (const WaterSheet& sheet : sheets_.sheets) {
        if (sheet.height >= camera.eye.y || !camera.sees(sheet.middle - origin_, sheet.radius)) {
            continue;
        }
        const auto first = static_cast<std::uint32_t>(sheet.first);
        const auto count = static_cast<std::uint32_t>(sheet.count);
        if (!seen_.empty() && seen_.back().height == sheet.height &&
            seen_.back().first + seen_.back().count == first) {
            seen_.back().count += count;
        } else {
            seen_.push_back({first, count, sheet.height});
        }
    }
}

void WaterLayer::draw(stratus::CommandList& commands, WaterPass pass) const {
    const Float4 origin{origin_.x, origin_.y, origin_.z, 0};
    commands.setVertexBuffer(0, corners_.get());
    commands.setConstants(std::as_bytes(std::span(&origin, 1)));
    const auto drawRun = [&](const Run& run) { commands.draw(run.count, 1, run.first, 0); };
    if (pass == WaterPass::Surface) {
        std::ranges::for_each(seen_, drawRun);
    } else {
        std::ranges::for_each(seen_ | std::views::reverse, drawRun);
    }
}

}  // namespace stageforge
