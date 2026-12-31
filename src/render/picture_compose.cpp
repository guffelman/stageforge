#include "render/picture_compose.hpp"

#include <array>
#include <span>

#include "render/pictures.hpp"
#include "render/pipeline.hpp"
#include "shaders/compose_frag.hpp"
#include "shaders/screen_vert.hpp"

namespace stageforge {
namespace {

struct Settings {
    std::array<float, 4> area{};
    std::array<float, 2> texel{};
    float weight = 1;
    std::uint32_t hasMarks = 0;
};

GpuPipeline screenPipeline(stratus::Device& device, const GpuShader& vertex, const GpuShader& pixel,
                           stratus::PipelineDesc desc) {
    desc.vertex = vertex.get();
    desc.fragment = pixel.get();
    return {device, device.createPipeline(desc), "pipeline"};
}

}  // namespace

PictureCompose::PictureCompose(stratus::Device& device)
    : device_(device),
      vertex_(makeShader(device, std::as_bytes(std::span(k_screen_vert_spv)),
                         stratus::ShaderStage::Vertex)),
      pixel_(makeShader(device, std::as_bytes(std::span(k_compose_frag_spv)),
                        stratus::ShaderStage::Fragment)),
      sum_(screenPipeline(device, vertex_, pixel_,
                          {.colorFormat = kOpenFormat, .blend = {.enabled = true}})),
      show_(screenPipeline(device, vertex_, pixel_,
                           {.colorFormat = kColorFormat,
                            .depthStencil = true,
                            .depthFormat = kDepthFormat,
                            .samples = kSamples})),
      clamp_(makeSampler(device, 0, 0)),
      blank_(uploadImage(device, stagekit::Image(1, 1, {0, 0, 0, 0}))) {}

void PictureCompose::resize(std::uint32_t width, std::uint32_t height) {
    if (width_ == width && height_ == height) {
        return;
    }
    width_ = width;
    height_ = height;
    scene_ = renderTarget(device_, kColorFormat, width, height);
    still_ = {};
}

void PictureCompose::fill(stratus::CommandList& commands, stratus::TextureHandle picture,
                          const Area& area, float weight, const Marks& marks) const {
    const Settings settings{
        .area = {area.x, area.y, area.width, area.height},
        .texel = {1 / static_cast<float>(width_), 1 / static_cast<float>(height_)},
        .weight = weight,
        .hasMarks = marks.sharp ? 1U : 0U};
    commands.setTexture(0, picture);
    commands.setTexture(1, marks.sharp ? marks.sharp : blank_.get());
    commands.setTexture(2, marks.seen ? marks.seen : blank_.get());
    for (std::uint32_t slot = 0; slot < 3; ++slot) {
        commands.setSampler(slot, clamp_.get());
    }
    commands.setConstants(std::as_bytes(std::span(&settings, 1)));
    commands.draw(3);
}

void PictureCompose::sum(stratus::CommandList& commands, float weight) {
    const Area whole{0, 0, static_cast<float>(width_), static_cast<float>(height_)};
    commands.beginRenderPass({.target = still_.get(), .clear = weight >= 1});
    commands.setViewport({0, 0, whole.width, whole.height, 0, 1});
    commands.setScissor({0, 0, width_, height_});
    commands.setPipeline(sum_.get());
    fill(commands, scene_.get(), whole, weight, {});
    commands.endRenderPass();
}

void PictureCompose::keepFirst(stratus::CommandList& commands) {
    if (!still_) {
        still_ = renderTarget(device_, kOpenFormat, width_, height_);
    }
    sum(commands, 1);
}

void PictureCompose::add(stratus::CommandList& commands, unsigned still) {
    sum(commands, 1 / static_cast<float>(still + 1));
}

void PictureCompose::draw(stratus::CommandList& commands, const Area& area, bool isStill,
                          const Marks& marks) const {
    const DrawGroup group(commands, "fit to the window");
    commands.setPipeline(show_.get());
    fill(commands, isStill ? still_.get() : scene_.get(), area, 1, marks);
}

}  // namespace stageforge
