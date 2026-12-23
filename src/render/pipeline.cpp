#include "render/pipeline.hpp"

#include <cstddef>

#include "render/instance.hpp"
#include "shaders/mesh_frag.hpp"
#include "shaders/mesh_vert.hpp"

namespace stageforge {
namespace {

struct Code {
    std::span<const unsigned char> spirv;
    std::span<const unsigned char> metal;
};

Gpu<SDL_GPUShader> shader(SDL_GPUDevice* device, const Code& code, SDL_GPUShaderStage stage) {
    const bool metal = (SDL_GetGPUShaderFormats(device) & SDL_GPU_SHADERFORMAT_MSL) != 0;
    const auto bytes = metal ? code.metal : code.spirv;
    SDL_GPUShaderCreateInfo info{};
    info.code = bytes.data();
    info.code_size = bytes.size();
    info.entrypoint = metal ? "main0" : "main";
    info.format = metal ? SDL_GPU_SHADERFORMAT_MSL : SDL_GPU_SHADERFORMAT_SPIRV;
    info.stage = stage;
    const bool pixels = stage == SDL_GPU_SHADERSTAGE_FRAGMENT;
    info.num_samplers = pixels ? stagekit::kTextureSlots : 0;
    info.num_uniform_buffers = pixels ? 2 : 3;
    info.num_storage_buffers = pixels ? 1 : 2;
    return owned(device, SDL_CreateGPUShader(device, &info));
}

SDL_GPUBlendFactor factor(std::uint8_t code, bool source) {
    switch (code) {
        case 0: return SDL_GPU_BLENDFACTOR_ZERO;
        case 1: return SDL_GPU_BLENDFACTOR_ONE;
        case 2: return source ? SDL_GPU_BLENDFACTOR_DST_COLOR : SDL_GPU_BLENDFACTOR_SRC_COLOR;
        case 3:
            return source ? SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_COLOR
                          : SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_COLOR;
        case 4: return SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        case 5: return SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        case 6: return SDL_GPU_BLENDFACTOR_DST_ALPHA;
        default: return SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA;
    }
}

SDL_GPUColorTargetBlendState blendState(const RenderState& state) {
    constexpr std::uint8_t kSubtract = 3;
    SDL_GPUColorTargetBlendState out{};
    const bool subtract = state.blend == kSubtract;
    out.enable_blend = state.blend == 1 || subtract;
    out.src_color_blendfactor = subtract ? SDL_GPU_BLENDFACTOR_ONE : factor(state.source, true);
    out.dst_color_blendfactor = subtract ? SDL_GPU_BLENDFACTOR_ONE : factor(state.target, false);
    out.color_blend_op = subtract ? SDL_GPU_BLENDOP_REVERSE_SUBTRACT : SDL_GPU_BLENDOP_ADD;
    out.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
    out.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
    out.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    return out;
}

SDL_GPUCullMode cullMode(std::uint8_t cull) {
    switch (cull) {
        case 1: return SDL_GPU_CULLMODE_FRONT;
        case 2: return SDL_GPU_CULLMODE_BACK;
        default: return SDL_GPU_CULLMODE_NONE;
    }
}

// Depth is reversed, 1 is near, so every comparison is flipped.
SDL_GPUCompareOp compareOp(std::uint8_t test) {
    constexpr std::array kReversed{
        SDL_GPU_COMPAREOP_NEVER,         SDL_GPU_COMPAREOP_GREATER,
        SDL_GPU_COMPAREOP_EQUAL,         SDL_GPU_COMPAREOP_GREATER_OR_EQUAL,
        SDL_GPU_COMPAREOP_LESS,          SDL_GPU_COMPAREOP_NOT_EQUAL,
        SDL_GPU_COMPAREOP_LESS_OR_EQUAL, SDL_GPU_COMPAREOP_ALWAYS};
    return kReversed[test & 7U];
}

}  // namespace

Gpu<SDL_GPUShader> vertexShader(SDL_GPUDevice* device) {
    return shader(device, {k_mesh_vert_spv, k_mesh_vert_msl}, SDL_GPU_SHADERSTAGE_VERTEX);
}

Gpu<SDL_GPUShader> pixelShader(SDL_GPUDevice* device) {
    return shader(device, {k_mesh_frag_spv, k_mesh_frag_msl}, SDL_GPU_SHADERSTAGE_FRAGMENT);
}

Gpu<SDL_GPUGraphicsPipeline> makePipeline(SDL_GPUDevice* device, const PipelineSpec& spec) {
    const std::array<SDL_GPUVertexBufferDescription, 2> buffers{
        {{0, sizeof(MeshVertex), SDL_GPU_VERTEXINPUTRATE_VERTEX, 0},
         {1, sizeof(Instance), SDL_GPU_VERTEXINPUTRATE_INSTANCE, 0}}};
    constexpr Uint32 kColors = offsetof(MeshVertex, colors);
    constexpr Uint32 kUvs = offsetof(MeshVertex, uvs);
    const std::array<SDL_GPUVertexAttribute, 12> attributes{{
        {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(MeshVertex, position)},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_BYTE4_NORM, offsetof(MeshVertex, normal)},
        {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, kUvs},
        {3, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, kUvs + 16},
        {4, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, kColors},
        {5, 0, SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, kColors + 4},
        {6, 0, SDL_GPU_VERTEXELEMENTFORMAT_UINT, offsetof(MeshVertex, bone)},
        {7, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 0},
        {8, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 16},
        {9, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, 32},
        {10, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(Instance, tint)},
        {11, 1, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, offsetof(Instance, ambient)},
    }};
    SDL_GPUColorTargetDescription color{};
    color.format = spec.format;
    color.blend_state = blendState(spec.state);
    SDL_GPUGraphicsPipelineCreateInfo info{};
    info.vertex_shader = spec.vertex;
    info.fragment_shader = spec.pixel;
    info.vertex_input_state = {buffers.data(), buffers.size(), attributes.data(),
                               attributes.size()};
    info.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    info.rasterizer_state.cull_mode = cullMode(spec.state.cull);
    info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_CLOCKWISE;
    info.multisample_state.sample_count = kSamples;
    info.depth_stencil_state.enable_depth_test = true;
    info.depth_stencil_state.enable_depth_write = spec.state.writesDepth;
    info.depth_stencil_state.compare_op = compareOp(spec.state.depthTest);
    info.target_info.color_target_descriptions = &color;
    info.target_info.num_color_targets = 1;
    info.target_info.has_depth_stencil_target = true;
    info.target_info.depth_stencil_format = kDepthFormat;
    return owned(device, SDL_CreateGPUGraphicsPipeline(device, &info));
}

}  // namespace stageforge
