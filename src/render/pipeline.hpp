#pragma once

#include "assets/room_mesh.hpp"
#include "render/gpu.hpp"

namespace stageforge {

inline constexpr std::uint32_t kSamples = 4;
inline constexpr stratus::TextureFormat kDepthFormat = stratus::TextureFormat::Depth32F;

struct MeshShaders {
    stratus::ShaderHandle vertex;
    stratus::ShaderHandle pixel;
};

[[nodiscard]] GpuShader makeShader(stratus::Device& device, std::span<const unsigned char> code,
                                   stratus::ShaderStage stage);
[[nodiscard]] GpuSampler makeSampler(stratus::Device& device, std::uint8_t wrapU,
                                     std::uint8_t wrapV);
[[nodiscard]] GpuShader vertexShader(stratus::Device& device);
[[nodiscard]] GpuShader pixelShader(stratus::Device& device);
[[nodiscard]] GpuPipeline makePipeline(stratus::Device& device, const MeshShaders& shaders,
                                       const RenderState& state);

}  // namespace stageforge
