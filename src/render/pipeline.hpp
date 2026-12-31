#pragma once

#include <array>

#include "assets/corner_pack.hpp"
#include "assets/room_mesh.hpp"
#include "render/gpu.hpp"

namespace stageforge {

inline constexpr std::uint32_t kSamples = 4;
inline constexpr stratus::TextureFormat kDepthFormat = stratus::TextureFormat::Depth32F;

enum class Copies : std::uint8_t { Instances, Plants };

struct MeshInputs {
    Copies copies = Copies::Instances;
    Corners corners = Corners::Full;
    auto operator<=>(const MeshInputs&) const = default;
};

struct MeshShaders {
    stratus::ShaderHandle vertex;
    stratus::ShaderHandle pixel;
};

[[nodiscard]] GpuShader makeShader(stratus::Device& device, std::span<const std::byte> code,
                                   stratus::ShaderStage stage);
[[nodiscard]] GpuSampler makeSampler(stratus::Device& device, std::uint8_t wrapU,
                                     std::uint8_t wrapV);
class WrapSamplers {
public:
    explicit WrapSamplers(stratus::Device& device);
    [[nodiscard]] stratus::SamplerHandle of(const TextureRef& texture) const;

private:
    std::array<GpuSampler, 9> samplers_;
};

[[nodiscard]] GpuShader vertexShader(stratus::Device& device);
[[nodiscard]] GpuShader pixelShader(stratus::Device& device);
[[nodiscard]] GpuPipeline makePipeline(stratus::Device& device, const MeshShaders& shaders,
                                       const RenderState& state, std::uint32_t samples,
                                       stratus::TextureFormat color = kColorFormat,
                                       const MeshInputs& inputs = {});

}  // namespace stageforge
