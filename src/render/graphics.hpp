#pragma once

#include <SDL3/SDL_video.h>

#include <functional>
#include <memory>

#include "platform/native_window.hpp"
#include "render/frame.hpp"
#include "render/gpu.hpp"
#include "stagekit/formats/image.hpp"

namespace stageforge {

class Graphics {
public:
    using Draw = std::function<void(const Frame&)>;

    Graphics(SDL_Window* window, bool hidden);

    [[nodiscard]] stratus::Device& device() const { return *device_; }
    [[nodiscard]] bool present(const Draw& draw);
    [[nodiscard]] stagekit::Image picture() const;

private:
    void resize(std::uint32_t width, std::uint32_t height);

    SDL_Window* window_;
    NativeWindow native_;
    std::unique_ptr<stratus::Device> device_;
    GpuTexture target_;
    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
};

}  // namespace stageforge
