#pragma once

#include "stagekit/formats/image.hpp"
#include "stratus/stratus.h"

namespace stageforge {

[[nodiscard]] stagekit::Image readPixels(stratus::Device& device, stratus::TextureHandle texture,
                                         int width, int height);

}  // namespace stageforge
