#pragma once

#include <cstdint>

#include "render/frame.hpp"
#include "render/gpu.hpp"

namespace stageforge {

class PictureCompose {
public:
    struct Marks {
        stratus::TextureHandle sharp;
        stratus::TextureHandle seen;
    };

    explicit PictureCompose(stratus::Device& device);

    void resize(std::uint32_t width, std::uint32_t height);
    [[nodiscard]] stratus::TextureHandle scene() const { return scene_.get(); }
    void keepFirst(stratus::CommandList& commands);
    void add(stratus::CommandList& commands, unsigned still);
    void draw(stratus::CommandList& commands, const Area& area, bool isStill,
              const Marks& marks) const;

private:
    void sum(stratus::CommandList& commands, float weight);
    void fill(stratus::CommandList& commands, stratus::TextureHandle picture, const Area& area,
              float weight, const Marks& marks) const;

    stratus::Device& device_;
    GpuShader vertex_;
    GpuShader pixel_;
    GpuPipeline sum_;
    GpuPipeline show_;
    GpuSampler clamp_;
    GpuTexture blank_;
    GpuTexture scene_;
    GpuTexture still_;
    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
};

}  // namespace stageforge
