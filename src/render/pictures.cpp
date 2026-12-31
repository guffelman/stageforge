#include "render/pictures.hpp"

#include <functional>
#include <span>
#include <string_view>

namespace stageforge {

GpuTexture uploadImage(stratus::Device& device, const stagekit::Image& image) {
    return {device,
            device.createTexture({.format = kColorFormat,
                                  .width = static_cast<std::uint32_t>(image.width),
                                  .height = static_cast<std::uint32_t>(image.height),
                                  .data = std::as_bytes(std::span(image.pixels)),
                                  .mipLevels = stratus::kFullMipChain,
                                  .generateMipmaps = true}),
            "picture"};
}

std::shared_ptr<const GpuTexture> Pictures::share(const stagekit::Image& image) {
    const auto bytes = std::as_bytes(std::span(image.pixels));
    const std::string_view pixels(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    std::weak_ptr<const GpuTexture>& known =
        shared_[{image.width, image.height, std::hash<std::string_view>{}(pixels)}];
    std::shared_ptr<const GpuTexture> out = known.lock();
    if (out == nullptr) {
        out = std::make_shared<const GpuTexture>(uploadImage(device_, image));
        known = out;
    }
    return out;
}

void Pictures::forgetUnused() {
    std::erase_if(shared_, [](const auto& entry) { return entry.second.expired(); });
}

}  // namespace stageforge
