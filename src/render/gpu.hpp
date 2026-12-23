#pragma once

#include <SDL3/SDL_gpu.h>

#include <memory>

#include "stagekit/utility/error.hpp"

namespace stageforge {

struct GpuRelease {
    SDL_GPUDevice* device = nullptr;
    void operator()(SDL_GPUBuffer* item) const { SDL_ReleaseGPUBuffer(device, item); }
    void operator()(SDL_GPUTransferBuffer* item) const {
        SDL_ReleaseGPUTransferBuffer(device, item);
    }
    void operator()(SDL_GPUTexture* item) const { SDL_ReleaseGPUTexture(device, item); }
    void operator()(SDL_GPUSampler* item) const { SDL_ReleaseGPUSampler(device, item); }
    void operator()(SDL_GPUShader* item) const { SDL_ReleaseGPUShader(device, item); }
    void operator()(SDL_GPUGraphicsPipeline* item) const {
        SDL_ReleaseGPUGraphicsPipeline(device, item);
    }
};

template <typename T>
using Gpu = std::unique_ptr<T, GpuRelease>;

template <typename T>
[[nodiscard]] Gpu<T> owned(SDL_GPUDevice* device, T* item) {
    if (item == nullptr) {
        stagekit::fail("graphics: {}", SDL_GetError());
    }
    return Gpu<T>(item, GpuRelease{device});
}

[[nodiscard]] inline Gpu<SDL_GPUTexture> renderTarget(
    SDL_GPUDevice* device, SDL_GPUTextureFormat format, SDL_GPUTextureUsageFlags usage,
    Uint32 width, Uint32 height, SDL_GPUSampleCount samples = SDL_GPU_SAMPLECOUNT_1) {
    SDL_GPUTextureCreateInfo info{};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = format;
    info.usage = usage;
    info.width = width;
    info.height = height;
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    info.sample_count = samples;
    return owned(device, SDL_CreateGPUTexture(device, &info));
}

}  // namespace stageforge
