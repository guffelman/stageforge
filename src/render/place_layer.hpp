#pragma once

#include <map>
#include <span>
#include <vector>

#include "render/frame.hpp"
#include "render/mesh.hpp"
#include "scene/camera.hpp"
#include "scene/place_light.hpp"

namespace stageforge {

struct PropDraw {
    const Mesh* mesh = nullptr;
    std::uint32_t firstInstance = 0;
    std::uint32_t instanceCount = 0;
    std::uint32_t casterCount = 0;
};

class PlaceLayer {
public:
    explicit PlaceLayer(stratus::Device& device);

    void prepare(const Frame& frame, const PlaceLight& light, const CameraView& camera,
                 float seconds);
    void setDraws(std::vector<PropDraw> draws, const stratus::BufferSlice& instances) {
        draws_ = std::move(draws);
        instances_ = instances;
    }
    void drawShadows(stratus::CommandList& commands);
    void drawSky(stratus::CommandList& commands) const;
    void draw(stratus::CommandList& commands, bool translucent);
    void drawWeather(stratus::CommandList& commands) const;

private:
    struct Shader {
        GpuShader vertex;
        GpuShader pixel;
    };

    [[nodiscard]] GpuPipeline screenPipeline(const GpuShader& pixel, bool blends) const;
    [[nodiscard]] stratus::PipelineHandle surfacePipeline(const RenderState& state);
    void bindFrame(stratus::CommandList& commands) const;
    void bindMesh(stratus::CommandList& commands, const PropDraw& draw) const;
    void setPicture(stratus::CommandList& commands, std::uint32_t slot, const Mesh& mesh,
                    const TextureRef& texture) const;
    void drawCaster(stratus::CommandList& commands, const PropDraw& draw) const;
    static void drawBatch(stratus::CommandList& commands, const PropDraw& draw, const Batch& batch,
                          std::uint32_t instances);

    stratus::Device& device_;
    Shader surface_;
    Shader shadow_;
    GpuShader skyVertex_;
    GpuShader skyPixel_;
    GpuShader rainPixel_;
    GpuPipeline sky_;
    GpuPipeline rain_;
    GpuPipeline shadowPipeline_;
    std::map<RenderState, GpuPipeline> surfaces_;
    GpuSampler repeat_;
    GpuSampler clamp_;
    GpuTexture white_;
    GpuTexture shadowDistances_;
    GpuTexture shadowDepth_;
    stratus::BufferSlice frame_;
    stratus::BufferSlice lamps_;
    stratus::BufferSlice cells_;
    stratus::BufferSlice instances_;
    std::vector<PropDraw> draws_;
    bool isLit_ = false;
    bool rains_ = false;
};

}  // namespace stageforge
