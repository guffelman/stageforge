#include "render/gpu_buffer.hpp"

#include <algorithm>

namespace stageforge {
namespace {

constexpr std::size_t kSmallest = 4096;

}  // namespace

void GpuBuffer::reserve(std::size_t size) {
    if (size <= capacity_) {
        return;
    }
    capacity_ = std::max(size * 2, kSmallest);
    SDL_GPUBufferCreateInfo buffer{};
    buffer.usage = usage_;
    buffer.size = static_cast<Uint32>(capacity_);
    buffer_ = owned(device_, SDL_CreateGPUBuffer(device_, &buffer));
    SDL_GPUTransferBufferCreateInfo staging{};
    staging.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    staging.size = buffer.size;
    staging_ = owned(device_, SDL_CreateGPUTransferBuffer(device_, &staging));
}

void GpuBuffer::copy(SDL_GPUCommandBuffer* commands, std::size_t size) {
    SDL_GPUCopyPass* pass = SDL_BeginGPUCopyPass(commands);
    const SDL_GPUTransferBufferLocation from{staging_.get(), 0};
    const SDL_GPUBufferRegion to{buffer_.get(), 0, static_cast<Uint32>(size)};
    SDL_UploadToGPUBuffer(pass, &from, &to, true);
    SDL_EndGPUCopyPass(pass);
}

}  // namespace stageforge
