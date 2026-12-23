#pragma once

#include <span>

#include "assets/room_mesh.hpp"
#include "render/gpu.hpp"

namespace stageforge {

inline constexpr SDL_GPUSampleCount kSamples = SDL_GPU_SAMPLECOUNT_4;
inline constexpr SDL_GPUTextureFormat kDepthFormat = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;

struct PipelineSpec {
    SDL_GPUShader* vertex = nullptr;
    SDL_GPUShader* pixel = nullptr;
    SDL_GPUTextureFormat format = SDL_GPU_TEXTUREFORMAT_INVALID;
    RenderState state;
};

[[nodiscard]] Gpu<SDL_GPUShader> vertexShader(SDL_GPUDevice* device);
[[nodiscard]] Gpu<SDL_GPUShader> pixelShader(SDL_GPUDevice* device);
[[nodiscard]] Gpu<SDL_GPUGraphicsPipeline> makePipeline(SDL_GPUDevice* device,
                                                        const PipelineSpec& spec);

}  // namespace stageforge
