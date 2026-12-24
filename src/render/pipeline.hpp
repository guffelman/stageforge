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

[[nodiscard]] GpuShader vertexShader(stratus::Device& device);
[[nodiscard]] GpuShader pixelShader(stratus::Device& device);
[[nodiscard]] GpuPipeline makePipeline(stratus::Device& device, const MeshShaders& shaders,
                                       const RenderState& state);

}  // namespace stageforge
