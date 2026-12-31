#include "render/picture_finish.hpp"

#include <algorithm>
#include <cstdint>
#include <span>

#include "render/pipeline.hpp"
#include "shaders/bloom_down_frag.hpp"
#include "shaders/bloom_up_frag.hpp"
#include "shaders/finish_frag.hpp"
#include "shaders/meter_frag.hpp"
#include "shaders/screen_vert.hpp"

namespace stageforge {
namespace {

using stratus::TextureFormat;

constexpr std::size_t kLevels = 6;
constexpr std::size_t kMeteredLevel = 3;
constexpr std::uint32_t kMeterWidth = 64;
constexpr std::uint32_t kMeterHeight = 36;
constexpr float kSpread = 0.6F;

template <std::size_t Size>
GpuShader shader(stratus::Device& device, const unsigned char (&code)[Size],
                 stratus::ShaderStage stage) {
    return makeShader(device, std::as_bytes(std::span(code)), stage);
}

template <std::size_t Size>
GpuPipeline screenPipeline(stratus::Device& device, const GpuShader& vertex,
                           const unsigned char (&code)[Size], stratus::PipelineDesc desc) {
    const GpuShader pixel = shader(device, code, stratus::ShaderStage::Fragment);
    desc.vertex = vertex.get();
    desc.fragment = pixel.get();
    return {device, device.createPipeline(desc), "pipeline"};
}

}  // namespace

struct PictureFinish::Settings {
    std::array<float, 4> area{0, 0, 1, 1};
    std::array<float, 2> step{};
    std::array<float, 2> texel{};
    float amount = 0;
    float vignette = 0;
    float exposure = 1;
    std::uint32_t isFirst = 0;
};

PictureFinish::PictureFinish(stratus::Device& device)
    : device_(device),
      vertex_(shader(device, k_screen_vert_spv, stratus::ShaderStage::Vertex)),
      down_(screenPipeline(device, vertex_, k_bloom_down_frag_spv, {.colorFormat = kOpenFormat})),
      up_(screenPipeline(device, vertex_, k_bloom_up_frag_spv,
                         {.colorFormat = kOpenFormat, .blend = {.enabled = true}})),
      meter_(
          screenPipeline(device, vertex_, k_meter_frag_spv, {.colorFormat = TextureFormat::R32F})),
      clamp_(makeSampler(device, 0, 0)),
      metered_{renderTarget(device, TextureFormat::R32F, kMeterWidth, kMeterHeight), kMeterWidth,
               kMeterHeight} {}

GpuPipeline PictureFinish::finishPipeline() const {
    return screenPipeline(device_, vertex_, k_finish_frag_spv,
                          {.colorFormat = kColorFormat,
                           .depthStencil = true,
                           .depthFormat = kDepthFormat,
                           .samples = samples_});
}

void PictureFinish::resize(const Frame& frame, const Area& area, std::uint32_t samples) {
    const bool isOther = samples_ != samples;
    if (isOther) {
        samples_ = samples;
        finish_ = finishPipeline();
    }
    if (isOther || width_ != frame.width || height_ != frame.height) {
        width_ = frame.width;
        height_ = frame.height;
        open_ = samples_ > 1 ? renderTarget(device_, kOpenFormat, width_, height_, samples_)
                             : GpuTexture{};
        resolved_ = renderTarget(device_, kOpenFormat, width_, height_);
        behind_ = {};
    }
    area_ = area;
    auto width = static_cast<std::uint32_t>(area.width);
    auto height = static_cast<std::uint32_t>(area.height);
    levels_.resize(kLevels);
    for (Level& level : levels_) {
        width = std::max(width / 2, 1U);
        height = std::max(height / 2, 1U);
        if (level.width != width || level.height != height) {
            level = {renderTarget(device_, kOpenFormat, width, height), width, height};
        }
    }
}

void PictureFinish::collect(const stagekit::Exposure& eye) {
    if (!pending_) {
        return;
    }
    std::vector<float> stops(std::size_t{kMeterWidth} * kMeterHeight);
    const auto status =
        device_.collectReadback(pending_.get(), std::as_writable_bytes(std::span(stops)));
    if (status == stratus::ReadbackStatus::Pending) {
        return;
    }
    if (status == stratus::ReadbackStatus::Failed) {
        stagekit::fail("graphics: cannot measure the picture");
    }
    pending_.release();
    eye_.see(std::move(stops), eye);
}

void PictureFinish::begin(const PlaceLight& light, float seconds, bool isStill) {
    isStill_ = isStill;
    if (isStill_) {
        return;
    }
    measures_ = light.exposure.has_value();
    exposure_ = light.day.exposure;
    if (!measures_) {
        return;
    }
    eye_.begin(seconds);
    collect(*light.exposure);
    eye_.adapt(*light.exposure);
    exposure_ = eye_.exposure().value_or(exposure_);
}

void PictureFinish::forget() {
    eye_.forget();
    pending_ = {};
}

std::array<float, 4> PictureFinish::shownPart() const {
    const auto width = static_cast<float>(width_);
    const auto height = static_cast<float>(height_);
    return {area_.x / width, area_.y / height, (area_.x + area_.width) / width,
            (area_.y + area_.height) / height};
}

void PictureFinish::fill(stratus::CommandList& commands, const Level& target,
                         const GpuPipeline& pipeline, const Settings& settings, bool keeps) const {
    commands.beginRenderPass({.target = target.picture.get(), .clear = !keeps});
    commands.setViewport(
        {0, 0, static_cast<float>(target.width), static_cast<float>(target.height), 0, 1});
    commands.setScissor({0, 0, target.width, target.height});
    commands.setPipeline(pipeline.get());
    commands.setSampler(0, clamp_.get());
    commands.setConstants(std::as_bytes(std::span(&settings, 1)));
    commands.draw(3);
    commands.endRenderPass();
}

void PictureFinish::shrink(stratus::CommandList& commands) const {
    Settings settings{.area = shownPart(),
                      .texel = {1 / static_cast<float>(width_), 1 / static_cast<float>(height_)},
                      .isFirst = 1};
    commands.setTexture(0, resolved_.get());
    for (const Level& level : levels_) {
        const auto width = static_cast<float>(level.width);
        const auto height = static_cast<float>(level.height);
        settings.step = {(settings.area[2] - settings.area[0]) / width,
                         (settings.area[3] - settings.area[1]) / height};
        fill(commands, level, down_, settings, false);
        settings = {.texel = {1 / width, 1 / height}};
        commands.setTexture(0, level.picture.get());
    }
}

void PictureFinish::spread(stratus::CommandList& commands) const {
    for (std::size_t at = levels_.size() - 1; at > 0; --at) {
        const Level& from = levels_[at];
        const Level& to = levels_[at - 1];
        commands.setTexture(0, from.picture.get());
        fill(commands, to, up_,
             {.step = {1 / static_cast<float>(to.width), 1 / static_cast<float>(to.height)},
              .texel = {1 / static_cast<float>(from.width), 1 / static_cast<float>(from.height)},
              .amount = kSpread},
             true);
    }
}

void PictureFinish::measure(stratus::CommandList& commands) {
    if (pending_) {
        return;
    }
    const Level& from = levels_[kMeteredLevel];
    commands.setTexture(0, from.picture.get());
    fill(commands, metered_, meter_,
         {.step = {1.0F / kMeterWidth, 1.0F / kMeterHeight},
          .texel = {1 / static_cast<float>(from.width), 1 / static_cast<float>(from.height)},
          .exposure = exposure_},
         false);
    pending_ = {device_, commands.readback(metered_.picture.get()), "readback"};
}

stratus::TextureHandle PictureFinish::keepBehind(stratus::CommandList& commands) {
    const DrawGroup group(commands, "copy for the water");
    if (!behind_) {
        behind_ = renderTarget(device_, kOpenFormat, width_, height_);
    }
    commands.blit(
        {.source = resolved_.get(), .target = behind_.get(), .filter = stratus::Filter::Nearest});
    return behind_.get();
}

void PictureFinish::prepare(stratus::CommandList& commands, float bloom) {
    const DrawGroup group(commands, "glow and exposure");
    const bool blooms = bloom > 0;
    const bool measures = measures_ && !isStill_;
    if (measures || blooms) {
        shrink(commands);
    }
    if (measures) {
        measure(commands);
    }
    if (blooms) {
        spread(commands);
    }
}

void PictureFinish::draw(stratus::CommandList& commands, const PlaceLight& light,
                         float bloom) const {
    const DrawGroup group(commands, "film");
    const Settings settings{
        .area = shownPart(),
        .step = {1 / static_cast<float>(width_), 1 / static_cast<float>(height_)},
        .amount = bloom,
        .vignette = light.vignette};
    commands.setPipeline(finish_.get());
    commands.setTexture(0, resolved_.get());
    commands.setTexture(1, levels_.front().picture.get());
    commands.setSampler(0, clamp_.get());
    commands.setSampler(1, clamp_.get());
    commands.setConstants(std::as_bytes(std::span(&settings, 1)));
    commands.draw(3);
}

}  // namespace stageforge
