#include "render/read_pixels.hpp"

#include <cstring>
#include <utility>

#include "render/gpu.hpp"

namespace stageforge {

stagekit::Image readPixels(SDL_GPUDevice* device, SDL_GPUTexture* texture, int width, int height,
                           bool bgra) {
    stagekit::Image image(width, height);
    const std::size_t size = image.pixels.size() * 4;
    SDL_GPUTransferBufferCreateInfo staging{};
    staging.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    staging.size = static_cast<Uint32>(size);
    const auto buffer = owned(device, SDL_CreateGPUTransferBuffer(device, &staging));
    SDL_GPUTextureRegion from{};
    from.texture = texture;
    from.w = static_cast<Uint32>(width);
    from.h = static_cast<Uint32>(height);
    from.d = 1;
    const SDL_GPUTextureTransferInfo to{buffer.get(), 0, 0, 0};
    SDL_GPUCommandBuffer* commands = SDL_AcquireGPUCommandBuffer(device);
    SDL_GPUCopyPass* pass = SDL_BeginGPUCopyPass(commands);
    SDL_DownloadFromGPUTexture(pass, &from, &to);
    SDL_EndGPUCopyPass(pass);
    SDL_SubmitGPUCommandBuffer(commands);
    SDL_WaitForGPUIdle(device);
    const void* data = SDL_MapGPUTransferBuffer(device, buffer.get(), false);
    if (data == nullptr) {
        stagekit::fail("graphics: {}", SDL_GetError());
    }
    std::memcpy(image.pixels.data(), data, size);
    SDL_UnmapGPUTransferBuffer(device, buffer.get());
    for (stagekit::Color& pixel : image.pixels) {
        if (bgra) {
            std::swap(pixel[0], pixel[2]);
        }
        pixel[3] = 255;
    }
    return image;
}

}  // namespace stageforge
