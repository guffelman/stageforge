#pragma once

#include <cstddef>
#include <memory>
#include <string>

#include "stagekit/plugin/world_picture.hpp"

namespace stageforge {

struct PictureOrder {
    std::string key;
    int mostPixels = 0;
    bool isExact = false;
    auto operator<=>(const PictureOrder&) const = default;
};

struct PictureRead {
    PictureOrder order;
    std::shared_ptr<const stagekit::WorldPicture> picture;
};

[[nodiscard]] std::size_t bytesOf(const stagekit::WorldPicture& picture);
[[nodiscard]] std::size_t levelBytes(stagekit::PictureFormat format, int width, int height);
[[nodiscard]] bool isSound(const stagekit::WorldPicture& picture);

}  // namespace stageforge
