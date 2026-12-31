#include "render/pictures.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iterator>
#include <span>
#include <vector>

namespace stageforge {
namespace {

using stagekit::PictureChannel;
using stagekit::PictureFormat;
using stratus::Swizzle;
using stratus::TextureFormat;

constexpr std::array kBlocks{PictureFormat::Bc1, PictureFormat::Bc3, PictureFormat::Bc4,
                             PictureFormat::Bc5, PictureFormat::Bc7};

TextureFormat formatOf(PictureFormat format) {
    switch (format) {
        case PictureFormat::Rgba8: break;
        case PictureFormat::Bc1: return TextureFormat::BC1;
        case PictureFormat::Bc3: return TextureFormat::BC3;
        case PictureFormat::Bc4: return TextureFormat::BC4;
        case PictureFormat::Bc5: return TextureFormat::BC5;
        case PictureFormat::Bc7: return TextureFormat::BC7;
    }
    return kColorFormat;
}

Swizzle swizzleOf(PictureChannel channel) {
    switch (channel) {
        case PictureChannel::Red: return Swizzle::Red;
        case PictureChannel::Green: return Swizzle::Green;
        case PictureChannel::Blue: return Swizzle::Blue;
        case PictureChannel::Alpha: return Swizzle::Alpha;
        case PictureChannel::Zero: return Swizzle::Zero;
        case PictureChannel::One: return Swizzle::One;
    }
    return Swizzle::Identity;
}

}  // namespace

GpuTexture uploadImage(stratus::Device& device, const stagekit::Image& image,
                       PictureDetail detail) {
    const bool isScaled = detail == PictureDetail::Scaled;
    return {device,
            device.createTexture({.format = kColorFormat,
                                  .width = static_cast<std::uint32_t>(image.width),
                                  .height = static_cast<std::uint32_t>(image.height),
                                  .data = std::as_bytes(std::span(image.pixels)),
                                  .mipLevels = isScaled ? stratus::kFullMipChain : 1,
                                  .generateMipmaps = isScaled}),
            "picture"};
}

GpuTexture uploadLevels(stratus::Device& device, const stagekit::Image& image,
                        std::span<const stagekit::Image> smaller) {
    std::vector<stagekit::Color> pixels = image.pixels;
    for (const stagekit::Image& level : smaller) {
        pixels.insert(pixels.end(), level.pixels.begin(), level.pixels.end());
    }
    return {device,
            device.createTexture({.format = kColorFormat,
                                  .width = static_cast<std::uint32_t>(image.width),
                                  .height = static_cast<std::uint32_t>(image.height),
                                  .data = std::as_bytes(std::span(pixels)),
                                  .mipLevels = static_cast<std::uint32_t>(smaller.size() + 1)}),
            "picture"};
}

GpuTexture uploadPicture(stratus::Device& device, const stagekit::WorldPicture& picture,
                         PictureDetail detail) {
    const std::size_t count = detail == PictureDetail::Exact ? 1 : picture.levels.size();
    std::vector<std::byte> data;
    for (const stagekit::Bytes& level : std::span(picture.levels).first(count)) {
        const auto bytes = std::as_bytes(std::span(level));
        data.insert(data.end(), bytes.begin(), bytes.end());
    }
    const bool isScaled =
        detail == PictureDetail::Scaled && count == 1 && picture.format == PictureFormat::Rgba8;
    const auto& [red, green, blue, alpha] = picture.channels;
    return {device,
            device.createTexture(
                {.format = formatOf(picture.format),
                 .width = static_cast<std::uint32_t>(picture.width),
                 .height = static_cast<std::uint32_t>(picture.height),
                 .data = data,
                 .mipLevels = isScaled ? stratus::kFullMipChain : static_cast<std::uint32_t>(count),
                 .generateMipmaps = isScaled,
                 .swizzle = {swizzleOf(red), swizzleOf(green), swizzleOf(blue), swizzleOf(alpha)}}),
            "picture"};
}

std::set<PictureFormat> blockFormats(const stratus::Device& device) {
    std::set<PictureFormat> out;
    std::ranges::copy_if(kBlocks, std::inserter(out, out.end()), [&](PictureFormat format) {
        return device.supportsFormat(formatOf(format));
    });
    return out;
}

std::shared_ptr<const SharedPicture> Pictures::share(const MeshData& mesh, std::size_t index) {
    const PictureKey key = pictureKey(mesh, index);
    std::weak_ptr<SharedPicture>& known = shared_[key];
    std::shared_ptr<SharedPicture> out = known.lock();
    if (out == nullptr) {
        out = std::make_shared<SharedPicture>();
        if (const auto cut = mesh.cutImages.find(index); cut != mesh.cutImages.end()) {
            out->texture = uploadLevels(device_, mesh.images[index], cut->second);
        } else if (!isStreamed(mesh, index)) {
            out->texture = uploadImage(device_, mesh.images[index],
                                       key.isExact ? PictureDetail::Exact : PictureDetail::Scaled);
        }
        known = out;
    }
    return out;
}

void Pictures::set(const PictureRead& read) {
    const auto found = shared_.find({.isExact = read.order.isExact, .name = read.order.key});
    const auto shared = found != shared_.end() ? found->second.lock() : nullptr;
    if (shared != nullptr && read.picture != nullptr) {
        shared->texture =
            uploadPicture(device_, *read.picture,
                          read.order.isExact ? PictureDetail::Exact : PictureDetail::Scaled);
    }
}

void Pictures::forgetUnused() {
    std::erase_if(shared_, [](const auto& entry) { return entry.second.expired(); });
}

}  // namespace stageforge
