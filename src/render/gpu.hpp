#pragma once

#include <span>
#include <string_view>
#include <utility>

#include "stagekit/utility/error.hpp"
#include "stratus/stratus.h"

namespace stageforge {

template <typename Handle>
class Gpu {
public:
    Gpu() = default;
    Gpu(stratus::Device& device, Handle handle, std::string_view what)
        : device_(&device), handle_(handle) {
        if (!handle_) {
            stagekit::fail("graphics: cannot make a {}", what);
        }
    }
    ~Gpu() {
        if (handle_) {
            device_->destroy(handle_);
        }
    }
    Gpu(Gpu&& other) noexcept
        : device_(other.device_), handle_(std::exchange(other.handle_, Handle{})) {}
    Gpu& operator=(Gpu&& other) noexcept {
        std::swap(device_, other.device_);
        std::swap(handle_, other.handle_);
        return *this;
    }
    Gpu(const Gpu&) = delete;
    Gpu& operator=(const Gpu&) = delete;

    [[nodiscard]] Handle get() const { return handle_; }
    void release() { handle_ = Handle{}; }
    explicit operator bool() const { return static_cast<bool>(handle_); }

private:
    stratus::Device* device_ = nullptr;
    Handle handle_;
};

using GpuBuffer = Gpu<stratus::BufferHandle>;
using GpuTexture = Gpu<stratus::TextureHandle>;
using GpuSampler = Gpu<stratus::SamplerHandle>;
using GpuShader = Gpu<stratus::ShaderHandle>;
using GpuPipeline = Gpu<stratus::PipelineHandle>;

class DrawGroup {
public:
    DrawGroup(stratus::CommandList& commands, const char* name) : commands_(commands) {
        commands_.pushGroup(name);
    }
    ~DrawGroup() { commands_.popGroup(); }
    DrawGroup(const DrawGroup&) = delete;
    DrawGroup& operator=(const DrawGroup&) = delete;

private:
    stratus::CommandList& commands_;
};

inline constexpr stratus::TextureFormat kColorFormat = stratus::TextureFormat::RGBA8;
inline constexpr stratus::TextureFormat kOpenFormat = stratus::TextureFormat::RGBA16F;

[[nodiscard]] GpuTexture renderTarget(stratus::Device& device, stratus::TextureFormat format,
                                      std::uint32_t width, std::uint32_t height,
                                      std::uint32_t samples = 1, bool isPassing = false);

template <typename T>
[[nodiscard]] GpuBuffer makeBuffer(stratus::Device& device, std::span<const T> data,
                                   stratus::BufferUsage usage) {
    if (data.empty()) {
        return {};
    }
    return {device, device.createBuffer({std::as_bytes(data), usage}), "buffer"};
}

template <typename T>
[[nodiscard]] stratus::BufferSlice frameData(stratus::CommandList& commands,
                                             std::span<const T> data, stratus::BufferUsage usage) {
    if (data.empty()) {
        return {};
    }
    const stratus::BufferSlice slice = commands.writeTransient(std::as_bytes(data), usage);
    if (!slice) {
        stagekit::fail("graphics: cannot make a buffer");
    }
    return slice;
}

}  // namespace stageforge
