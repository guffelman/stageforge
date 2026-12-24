#include "render/read_pixels.hpp"

#include <span>

#include "stagekit/utility/error.hpp"

namespace stageforge {

stagekit::Image readPixels(stratus::Device& device, stratus::TextureHandle texture, int width,
                           int height) {
    stagekit::Image image(width, height);
    if (!device.readTexture(texture, std::as_writable_bytes(std::span(image.pixels)))) {
        stagekit::fail("graphics: cannot read the picture back");
    }
    for (stagekit::Color& pixel : image.pixels) {
        pixel[3] = 255;
    }
    return image;
}

}  // namespace stageforge
