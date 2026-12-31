#include "assets/picture_order.hpp"

#include <algorithm>

namespace stageforge {
namespace {

using stagekit::PictureFormat;

constexpr std::size_t kBlockSide = 4;
constexpr std::size_t kSmallBlock = 8;
constexpr std::size_t kLargeBlock = 16;
constexpr std::size_t kPixelBytes = 4;

std::size_t blocksAlong(int size) {
    return (static_cast<std::size_t>(size) + kBlockSide - 1) / kBlockSide;
}

}  // namespace

std::size_t levelBytes(PictureFormat format, int width, int height) {
    const std::size_t blocks = blocksAlong(width) * blocksAlong(height);
    switch (format) {
        case PictureFormat::Rgba8:
            return static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * kPixelBytes;
        case PictureFormat::Bc1:
        case PictureFormat::Bc4: return blocks * kSmallBlock;
        case PictureFormat::Bc3:
        case PictureFormat::Bc5:
        case PictureFormat::Bc7: return blocks * kLargeBlock;
    }
    return 0;
}

std::size_t bytesOf(const stagekit::WorldPicture& picture) {
    std::size_t out = 0;
    for (const stagekit::Bytes& level : picture.levels) {
        out += level.size();
    }
    return out;
}

bool isSound(const stagekit::WorldPicture& picture) {
    if (picture.width <= 0 || picture.height <= 0 || picture.levels.empty()) {
        return false;
    }
    int width = picture.width;
    int height = picture.height;
    for (const stagekit::Bytes& level : picture.levels) {
        if (level.size() != levelBytes(picture.format, width, height)) {
            return false;
        }
        width = std::max(width / 2, 1);
        height = std::max(height / 2, 1);
    }
    return true;
}

}  // namespace stageforge
