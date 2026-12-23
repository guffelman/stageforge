#pragma once

#include <cstring>
#include <span>

#include "render/gpu.hpp"

namespace stageforge {

class GpuBuffer {
public:
    GpuBuffer(SDL_GPUDevice* device, SDL_GPUBufferUsageFlags usage)
        : device_(device), usage_(usage) {}

    template <typename T>
    void upload(SDL_GPUCommandBuffer* commands, std::span<const T> data) {
        const auto bytes = std::as_bytes(data);
        if (bytes.empty()) {
            reserve(sizeof(T));
            return;
        }
        reserve(bytes.size());
        void* target = SDL_MapGPUTransferBuffer(device_, staging_.get(), true);
        if (target == nullptr) {
            stagekit::fail("graphics: {}", SDL_GetError());
        }
        std::memcpy(target, bytes.data(), bytes.size());
        SDL_UnmapGPUTransferBuffer(device_, staging_.get());
        copy(commands, bytes.size());
    }

    [[nodiscard]] SDL_GPUBuffer* get() const { return buffer_.get(); }

private:
    void reserve(std::size_t size);
    void copy(SDL_GPUCommandBuffer* commands, std::size_t size);

    SDL_GPUDevice* device_;
    SDL_GPUBufferUsageFlags usage_;
    Gpu<SDL_GPUBuffer> buffer_;
    Gpu<SDL_GPUTransferBuffer> staging_;
    std::size_t capacity_ = 0;
};

}  // namespace stageforge
