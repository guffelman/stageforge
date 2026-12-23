#pragma once

#include <SDL3/SDL_gpu.h>

#include "stagekit/formats/image.hpp"

namespace stageforge {

[[nodiscard]] stagekit::Image readPixels(SDL_GPUDevice* device, SDL_GPUTexture* texture, int width,
                                         int height, bool bgra);

}  // namespace stageforge
