#include "render/graphics.hpp"

#include "render/read_pixels.hpp"

namespace stageforge {
namespace {

struct Size {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
};

Size pixelSize(SDL_Window* window) {
    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(window, &width, &height);
    return {static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height)};
}

}  // namespace

Graphics::Graphics(SDL_Window* window, bool hidden) : window_(window) {
    if (!hidden) {
        native_ = openNativeWindow(window);
    }
    const Size size = pixelSize(window);
    device_ = stratus::createDevice({.backend = graphicsBackend(),
                                     .window = native_.handle,
                                     .width = size.width,
                                     .height = size.height});
    if (device_ == nullptr) {
        stagekit::fail("graphics: this computer has no graphics card that can draw here");
    }
}

void Graphics::resize(std::uint32_t width, std::uint32_t height) {
    if (width_ == width && height_ == height) {
        return;
    }
    device_->resize(width, height);
    if (width > 0 && height > 0) {
        target_ = renderTarget(*device_, kColorFormat, width, height);
    }
    width_ = width;
    height_ = height;
}

bool Graphics::present(const Draw& draw) {
    const Size size = pixelSize(window_);
    resize(size.width, size.height);
    stratus::CommandList* commands = device_->beginFrame();
    if (commands == nullptr) {
        return false;
    }
    draw({commands, target_.get(), width_, height_});
    if (native_.handle.system != stratus::WindowSystem::None) {
        commands->blit({.source = target_.get(), .filter = stratus::Filter::Nearest});
    }
    device_->endFrame();
    return true;
}

stagekit::Image Graphics::picture() const {
    return readPixels(*device_, target_.get(), static_cast<int>(width_), static_cast<int>(height_));
}

}  // namespace stageforge
