#pragma once

#include <map>
#include <memory>
#include <span>
#include <vector>

#include "render/frame.hpp"
#include "render/gpu.hpp"
#include "render/pipeline.hpp"
#include "scene/camera.hpp"
#include "scene/playing_effect.hpp"
#include "stagekit/preview/particle_faces.hpp"

namespace stageforge {

class EffectLayer {
public:
    explicit EffectLayer(stratus::Device& device);

    void setSamples(std::uint32_t samples);
    void prepare(const Frame& frame, std::span<const EffectInstance> effects,
                 const CameraView& camera);
    void draw(stratus::CommandList& commands, const stratus::BufferSlice& camera);

private:
    struct Picture {
        GpuTexture image;
        GpuSampler sampler;
    };
    using Pictures = std::vector<std::vector<Picture>>;
    struct Run {
        const Picture* picture = nullptr;
        const Picture* cover = nullptr;
        const stagekit::DrawStyle* style = nullptr;
        std::uint32_t first = 0;
        std::uint32_t count = 0;
    };

    [[nodiscard]] stratus::PipelineHandle pipeline(const stagekit::ParticleBlend& blend);
    [[nodiscard]] Picture makePicture(const stagekit::Texture& texture) const;
    [[nodiscard]] const Pictures& picturesOf(const std::shared_ptr<const PlayingEffect>& effect);

    stratus::Device& device_;
    GpuShader vertexShader_;
    GpuShader pixelShader_;
    Picture white_;
    std::map<stagekit::ParticleBlend, GpuPipeline> pipelines_;
    std::map<std::shared_ptr<const PlayingEffect>, Pictures> pictures_;
    std::vector<Run> runs_;
    std::uint32_t samples_ = kSamples;
    stratus::BufferSlice corners_;
};

}  // namespace stageforge
