#include "render/effect_layer.hpp"

#include <array>
#include <cstddef>

#include "render/mesh.hpp"
#include "render/pipeline.hpp"
#include "shaders/particle_frag.hpp"
#include "shaders/particle_vert.hpp"

namespace stageforge {
namespace {

using stagekit::ParticleVertex;
using stratus::BlendFactor;
using stratus::VertexFormat;

constexpr std::uint32_t kPictureSlot = 0;
constexpr std::uint32_t kCoverSlot = 1;
constexpr std::uint32_t kFrameSlot = 0;

struct DrawConstants {
    std::uint32_t colorMode = 0;
    std::uint32_t plainAlpha = 0;
};

BlendFactor factor(std::uint8_t code) {
    constexpr std::array kFactors{BlendFactor::Zero,     BlendFactor::One,
                                  BlendFactor::SrcColor, BlendFactor::InvSrcColor,
                                  BlendFactor::DstColor, BlendFactor::InvDstColor,
                                  BlendFactor::SrcAlpha, BlendFactor::InvSrcAlpha,
                                  BlendFactor::DstAlpha, BlendFactor::InvDstAlpha};
    return kFactors.at(code);
}

}  // namespace

EffectLayer::EffectLayer(stratus::Device& device)
    : device_(device),
      vertexShader_(makeShader(device, std::as_bytes(std::span(k_particle_vert_spv)),
                               stratus::ShaderStage::Vertex)),
      pixelShader_(makeShader(device, std::as_bytes(std::span(k_particle_frag_spv)),
                              stratus::ShaderStage::Fragment)),
      white_{uploadImage(device, stagekit::Image(1, 1, {255, 255, 255, 255})),
             makeSampler(device, 0, 0)} {}

stratus::PipelineHandle EffectLayer::pipeline(const stagekit::ParticleBlend& blend) {
    GpuPipeline& pipeline = pipelines_[blend];
    if (!pipeline) {
        constexpr std::array<stratus::VertexBufferLayout, 1> kBuffers{
            {{sizeof(ParticleVertex), false}}};
        constexpr std::array<stratus::VertexAttribute, 4> kAttributes{{
            {0, 0, VertexFormat::Float3, offsetof(ParticleVertex, position)},
            {1, 0, VertexFormat::Float4, offsetof(ParticleVertex, uv)},
            {2, 0, VertexFormat::UByte4Norm, offsetof(ParticleVertex, primary)},
            {3, 0, VertexFormat::UByte4Norm, offsetof(ParticleVertex, secondary)},
        }};
        const stratus::PipelineDesc desc{.vertex = vertexShader_.get(),
                                         .fragment = pixelShader_.get(),
                                         .colorFormat = kColorFormat,
                                         .vertexBuffers = kBuffers,
                                         .attributes = kAttributes,
                                         .depthStencil = true,
                                         .blend = {.enabled = blend.mode == 1,
                                                   .srcColor = factor(blend.source),
                                                   .dstColor = factor(blend.target),
                                                   .colorOp = stratus::BlendOp::Add,
                                                   .srcAlpha = BlendFactor::Zero,
                                                   .dstAlpha = BlendFactor::One,
                                                   .alphaOp = stratus::BlendOp::Add},
                                         .depth = {.test = blend.depthTest,
                                                   .write = blend.depthWrite,
                                                   .compare = stratus::CompareOp::GreaterEqual},
                                         .cull = stratus::CullMode::None,
                                         .depthFormat = kDepthFormat,
                                         .depthClip = !device_.supportsDepthClamp(),
                                         .samples = samples_};
        pipeline = {device_, device_.createPipeline(desc), "pipeline"};
    }
    return pipeline.get();
}

void EffectLayer::setSamples(std::uint32_t samples) {
    if (samples_ != samples) {
        samples_ = samples;
        pipelines_.clear();
    }
}

EffectLayer::Picture EffectLayer::makePicture(const stagekit::Texture& texture) const {
    return {uploadImage(device_, stagekit::Image::decode(texture)),
            makeSampler(device_, texture.wrapS(), texture.wrapT())};
}

const EffectLayer::Pictures& EffectLayer::picturesOf(
    const std::shared_ptr<const PlayingEffect>& effect) {
    const auto [found, isNew] = pictures_.try_emplace(effect);
    if (isNew) {
        for (const EffectPart& part : effect->parts) {
            std::vector<Picture>& pictures = found->second.emplace_back();
            for (const stagekit::Texture& texture : part.textures) {
                pictures.push_back(makePicture(texture));
            }
        }
    }
    return found->second;
}

void EffectLayer::prepare(const Frame& frame, std::span<const EffectInstance> effects,
                          const CameraView& camera) {
    std::erase_if(pictures_, [](const auto& kept) { return kept.first.use_count() == 1; });
    runs_.clear();
    const auto axis = [&](std::size_t row) {
        const auto& cells = camera.rows[row];
        return stagekit::Vec3{cells[0], cells[1], cells[2]};
    };
    const stagekit::ParticleView view{axis(0), axis(1), axis(2)};
    std::vector<ParticleVertex> corners;
    for (const EffectInstance& instance : effects) {
        const Pictures& pictures = picturesOf(instance.effect);
        for (std::size_t index = 0; index < pictures.size(); ++index) {
            const stagekit::Emitter& emitter = instance.effect->parts[index].emitter;
            const stagekit::DrawStyle& style = emitter.style().draw;
            for (const auto& run : stagekit::particleFaces(emitter, instance.place, view)) {
                runs_.push_back({.picture = &pictures[index].at(run.texture),
                                 .cover = style.cover ? &pictures[index].at(*style.cover) : &white_,
                                 .style = &style,
                                 .first = static_cast<std::uint32_t>(corners.size()),
                                 .count = static_cast<std::uint32_t>(run.corners.size())});
                corners.insert(corners.end(), run.corners.begin(), run.corners.end());
            }
        }
    }
    corners_ = frameData<ParticleVertex>(*frame.commands, corners, stratus::BufferUsage::Vertex);
}

void EffectLayer::draw(stratus::CommandList& commands, const stratus::BufferSlice& camera) {
    if (runs_.empty()) {
        return;
    }
    commands.setUniformBuffer(kFrameSlot, camera.buffer, camera.offset);
    commands.setVertexBuffer(0, corners_.buffer, corners_.offset);
    const auto setPicture = [&](std::uint32_t slot, const Picture& picture) {
        commands.setTexture(slot, picture.image.get());
        commands.setSampler(slot, picture.sampler.get());
    };
    for (const Run& run : runs_) {
        commands.setPipeline(pipeline(run.style->blend));
        setPicture(kPictureSlot, *run.picture);
        setPicture(kCoverSlot, *run.cover);
        const DrawConstants constants{run.style->colorMode, run.style->plainAlpha ? 1U : 0U};
        commands.setConstants(std::as_bytes(std::span(&constants, 1)));
        commands.draw(run.count, 1, run.first, 0);
    }
}

}  // namespace stageforge
