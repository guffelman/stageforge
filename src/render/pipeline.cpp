#include "render/pipeline.hpp"

#include <array>
#include <cstddef>

#include "scene/instance.hpp"
#include "shaders/mesh_frag.hpp"
#include "shaders/mesh_vert.hpp"

namespace stageforge {
namespace {

using stratus::BlendFactor;
using stratus::CompareOp;
using stratus::VertexFormat;

stratus::AddressMode addressMode(std::uint8_t wrap) {
    switch (wrap) {
        case 0: return stratus::AddressMode::ClampToEdge;
        case 2: return stratus::AddressMode::MirroredRepeat;
        default: return stratus::AddressMode::Repeat;
    }
}

BlendFactor factor(std::uint8_t code, bool source) {
    switch (code) {
        case 0: return BlendFactor::Zero;
        case 1: return BlendFactor::One;
        case 2: return source ? BlendFactor::DstColor : BlendFactor::SrcColor;
        case 3: return source ? BlendFactor::InvDstColor : BlendFactor::InvSrcColor;
        case 4: return BlendFactor::SrcAlpha;
        case 5: return BlendFactor::InvSrcAlpha;
        case 6: return BlendFactor::DstAlpha;
        default: return BlendFactor::InvDstAlpha;
    }
}

stratus::BlendState blendState(const RenderState& state) {
    constexpr std::uint8_t kSubtract = 3;
    const bool subtract = state.blend == kSubtract;
    return {.enabled = state.blend == 1 || subtract,
            .srcColor = subtract ? BlendFactor::One : factor(state.source, true),
            .dstColor = subtract ? BlendFactor::One : factor(state.target, false),
            .colorOp = subtract ? stratus::BlendOp::ReverseSubtract : stratus::BlendOp::Add,
            .srcAlpha = BlendFactor::Zero,
            .dstAlpha = BlendFactor::One,
            .alphaOp = stratus::BlendOp::Add};
}

stratus::CullMode cullMode(std::uint8_t cull) {
    constexpr std::uint8_t kClockwise = 1;
    constexpr std::uint8_t kCounterClockwise = 2;
    switch (cull) {
        case kClockwise: return stratus::CullMode::Back;
        case kCounterClockwise: return stratus::CullMode::Front;
        default: return stratus::CullMode::None;
    }
}

CompareOp compareOp(std::uint8_t test) {
    constexpr std::array kReversed{CompareOp::Never,        CompareOp::Greater, CompareOp::Equal,
                                   CompareOp::GreaterEqual, CompareOp::Less,    CompareOp::NotEqual,
                                   CompareOp::LessEqual,    CompareOp::Always};
    return kReversed[test & 7U];
}

}  // namespace

GpuShader makeShader(stratus::Device& device, std::span<const std::byte> code,
                     stratus::ShaderStage stage) {
    return {device, device.createShader({.stage = stage, .code = code}), "shader"};
}

GpuSampler makeSampler(stratus::Device& device, std::uint8_t wrapU, std::uint8_t wrapV) {
    return {device,
            device.createSampler({.addressU = addressMode(wrapU),
                                  .addressV = addressMode(wrapV),
                                  .maxAnisotropy = 8,
                                  .maxLod = 16}),
            "sampler"};
}

GpuShader vertexShader(stratus::Device& device) {
    return makeShader(device, std::as_bytes(std::span(k_mesh_vert_spv)),
                      stratus::ShaderStage::Vertex);
}

GpuShader pixelShader(stratus::Device& device) {
    return makeShader(device, std::as_bytes(std::span(k_mesh_frag_spv)),
                      stratus::ShaderStage::Fragment);
}

GpuPipeline makePipeline(stratus::Device& device, const MeshShaders& shaders,
                         const RenderState& state) {
    constexpr std::array<stratus::VertexBufferLayout, 2> kBuffers{
        {{sizeof(MeshVertex), false}, {sizeof(Instance), true}}};
    constexpr std::uint32_t kColors = offsetof(MeshVertex, colors);
    constexpr std::uint32_t kUvs = offsetof(MeshVertex, uvs);
    constexpr std::array<stratus::VertexAttribute, 12> kAttributes{{
        {0, 0, VertexFormat::Float3, offsetof(MeshVertex, position)},
        {1, 0, VertexFormat::Byte4Norm, offsetof(MeshVertex, normal)},
        {2, 0, VertexFormat::Float4, kUvs},
        {3, 0, VertexFormat::Float4, kUvs + 16},
        {4, 0, VertexFormat::UByte4Norm, kColors},
        {5, 0, VertexFormat::UByte4Norm, kColors + 4},
        {6, 0, VertexFormat::UInt, offsetof(MeshVertex, bone)},
        {7, 1, VertexFormat::Float4, 0},
        {8, 1, VertexFormat::Float4, 16},
        {9, 1, VertexFormat::Float4, 32},
        {10, 1, VertexFormat::Float4, offsetof(Instance, tint)},
        {11, 1, VertexFormat::Float4, offsetof(Instance, ambient)},
    }};
    const stratus::PipelineDesc desc{
        .vertex = shaders.vertex,
        .fragment = shaders.pixel,
        .colorFormat = kColorFormat,
        .vertexBuffers = kBuffers,
        .attributes = kAttributes,
        .depthStencil = true,
        .blend = blendState(state),
        .depth = {.test = true, .write = state.writesDepth, .compare = compareOp(state.depthTest)},
        .cull = cullMode(state.cull),
        .depthFormat = kDepthFormat,
        .depthClip = !device.supportsDepthClamp(),
        .samples = kSamples};
    return {device, device.createPipeline(desc), "pipeline"};
}

}  // namespace stageforge
