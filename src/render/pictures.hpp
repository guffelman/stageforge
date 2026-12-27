#pragma once

#include <compare>
#include <cstddef>
#include <map>
#include <memory>

#include "render/gpu.hpp"
#include "stagekit/formats/image.hpp"

namespace stageforge {

class Pictures {
public:
    explicit Pictures(stratus::Device& device) : device_(device) {}

    void forgetUnused();
    [[nodiscard]] stratus::Device& device() const { return device_; }
    [[nodiscard]] std::shared_ptr<const GpuTexture> share(const stagekit::Image& image);

private:
    struct Look {
        int width = 0;
        int height = 0;
        std::size_t pixels = 0;
        auto operator<=>(const Look&) const = default;
    };

    stratus::Device& device_;
    std::map<Look, std::weak_ptr<const GpuTexture>> shared_;
};

[[nodiscard]] GpuTexture uploadImage(stratus::Device& device, const stagekit::Image& image);

}  // namespace stageforge
