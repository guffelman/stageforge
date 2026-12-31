#pragma once

#include <map>
#include <memory>
#include <set>
#include <span>

#include "assets/picture_key.hpp"
#include "assets/picture_order.hpp"
#include "render/gpu.hpp"
#include "stagekit/formats/image.hpp"

namespace stageforge {

enum class PictureDetail { Scaled, Exact };

struct SharedPicture {
    GpuTexture texture;
};

class Pictures {
public:
    explicit Pictures(stratus::Device& device) : device_(device) {}

    void forgetUnused();
    void set(const PictureRead& read);
    [[nodiscard]] stratus::Device& device() const { return device_; }
    [[nodiscard]] std::shared_ptr<const SharedPicture> share(const MeshData& mesh,
                                                             std::size_t index);

private:
    stratus::Device& device_;
    std::map<PictureKey, std::weak_ptr<SharedPicture>> shared_;
};

[[nodiscard]] GpuTexture uploadImage(stratus::Device& device, const stagekit::Image& image,
                                     PictureDetail detail = PictureDetail::Scaled);
[[nodiscard]] GpuTexture uploadLevels(stratus::Device& device, const stagekit::Image& image,
                                      std::span<const stagekit::Image> smaller);
[[nodiscard]] GpuTexture uploadPicture(stratus::Device& device,
                                       const stagekit::WorldPicture& picture, PictureDetail detail);
[[nodiscard]] std::set<stagekit::PictureFormat> blockFormats(const stratus::Device& device);

}  // namespace stageforge
