#pragma once

#include <array>
#include <optional>
#include <vector>

#include "render/frame.hpp"
#include "render/gpu.hpp"
#include "render/pipeline.hpp"
#include "scene/auto_exposure.hpp"
#include "scene/place_light.hpp"

namespace stageforge {

class PictureFinish {
public:
    explicit PictureFinish(stratus::Device& device);

    void resize(const Frame& frame, const Area& area, std::uint32_t samples);
    void begin(const PlaceLight& light, float seconds, bool isStill);
    void forget();
    [[nodiscard]] float exposure() const { return exposure_; }
    [[nodiscard]] bool isSettled() const { return !measures_ || eye_.isSettled(); }
    [[nodiscard]] stratus::TextureHandle target() const {
        return open_ ? open_.get() : resolved_.get();
    }
    [[nodiscard]] stratus::TextureHandle resolved() const {
        return open_ ? resolved_.get() : stratus::TextureHandle{};
    }
    [[nodiscard]] stratus::TextureHandle keepBehind(stratus::CommandList& commands);
    void prepare(stratus::CommandList& commands, float bloom);
    void draw(stratus::CommandList& commands, const PlaceLight& light, float bloom) const;

private:
    struct Level {
        GpuTexture picture;
        std::uint32_t width = 0;
        std::uint32_t height = 0;
    };
    struct Settings;

    void collect(const stagekit::Exposure& eye);
    void measure(stratus::CommandList& commands);
    void shrink(stratus::CommandList& commands) const;
    void spread(stratus::CommandList& commands) const;
    void fill(stratus::CommandList& commands, const Level& target, const GpuPipeline& pipeline,
              const Settings& settings, bool keeps) const;
    [[nodiscard]] std::array<float, 4> shownPart() const;
    [[nodiscard]] GpuPipeline finishPipeline() const;

    stratus::Device& device_;
    GpuShader vertex_;
    GpuPipeline down_;
    GpuPipeline up_;
    GpuPipeline meter_;
    GpuPipeline finish_;
    GpuSampler clamp_;
    GpuTexture open_;
    GpuTexture resolved_;
    GpuTexture behind_;
    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
    std::uint32_t samples_ = 0;
    Area area_;
    std::vector<Level> levels_;
    Level metered_;
    Gpu<stratus::ReadbackHandle> pending_;
    AutoExposure eye_;
    float exposure_ = 1;
    bool measures_ = false;
    bool isStill_ = false;
};

}  // namespace stageforge
