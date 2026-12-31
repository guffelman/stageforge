#pragma once

#include <array>
#include <compare>
#include <map>
#include <optional>
#include <span>
#include <vector>

#include "render/frame.hpp"
#include "render/glass_order.hpp"
#include "render/mesh.hpp"
#include "render/pipeline.hpp"
#include "render/sky_dome.hpp"
#include "render/water_layer.hpp"
#include "scene/camera.hpp"
#include "scene/place_light.hpp"
#include "scene/view_quality.hpp"

namespace stageforge {

struct PropDraw {
    const Mesh* mesh = nullptr;
    std::uint32_t firstInstance = 0;
    std::uint32_t instanceCount = 0;
    std::uint32_t casterCount = 0;
    std::size_t step = 0;
    StepBands bands;
};

struct PlaceView {
    float seconds = 0;
    float height = 1;
    float noise = 0;
    std::optional<float> openExposure;
    WaterView water;
};

struct PlantLot {
    const Mesh* mesh = nullptr;
    stratus::BufferHandle pieces;
    std::uint32_t first = 0;
    std::uint32_t count = 0;
    stratus::BufferSlice patch;
};

struct PropDraws {
    std::vector<PropDraw> props;
    std::vector<GlassDraw> glass;
    std::vector<PlantLot> plants;
};

class PlaceLayer {
public:
    explicit PlaceLayer(stratus::Device& device);

    void setQuality(const QualityStep& step, std::uint32_t samples);
    void prepare(const Frame& frame, const PlaceLight& light, const CameraView& camera,
                 const PlaceView& view);
    void setDraws(PropDraws draws, const stratus::BufferSlice& instances) {
        draws_ = std::move(draws);
        instances_ = instances;
    }
    void drawShadows(stratus::CommandList& commands);
    void drawSky(stratus::CommandList& commands) const;
    void draw(stratus::CommandList& commands, Layer layer);
    void drawWater(stratus::CommandList& commands, WaterPass pass,
                   stratus::TextureHandle behind = {}) const;
    [[nodiscard]] bool mirrors() const { return isOpen_ && mirrorSteps_ > 0 && water_.isSeen(); }
    void drawGlass(stratus::CommandList& commands);
    void drawWeather(stratus::CommandList& commands) const;

private:
    enum class Blank : std::uint8_t { White, Flat, Clear, Matte, Bare };
    struct Shader {
        GpuShader vertex;
        GpuShader pixel;
    };
    struct SurfaceKind {
        RenderState state;
        bool isLayered = false;
        bool isOpen = false;
        std::uint32_t samples = kSamples;
        MeshInputs inputs;
        auto operator<=>(const SurfaceKind&) const = default;
    };

    [[nodiscard]] GpuPipeline screenPipeline(const GpuShader& pixel, bool blends,
                                             stratus::TextureFormat color) const;
    [[nodiscard]] stratus::PipelineHandle surfacePipeline(const Mesh& mesh, const Batch& batch,
                                                          Copies copies = Copies::Instances);
    void writeTones(stratus::CommandList& commands, const PlaceLight& light);
    void drawPlants(stratus::CommandList& commands, Layer layer);
    void bindFrame(stratus::CommandList& commands) const;
    void bindSurfaces(stratus::CommandList& commands) const;
    void bindMesh(stratus::CommandList& commands, const Mesh& mesh, Corners corners) const;
    void bindPlain(stratus::CommandList& commands, const Mesh& mesh, const Batch& batch) const;
    void bindLayers(stratus::CommandList& commands, const Mesh& mesh, const Batch& batch) const;
    void bindPictures(stratus::CommandList& commands, const Mesh& mesh, const Batch& batch) const;
    void setPicture(stratus::CommandList& commands, std::uint32_t slot, const Mesh& mesh,
                    std::optional<std::size_t> picture, Blank blank = Blank::White) const;
    void drawCaster(stratus::CommandList& commands, const PropDraw& draw) const;
    void drawCaster(stratus::CommandList& commands, const PropDraw& draw, Corners corners) const;
    static void drawBatch(stratus::CommandList& commands, const Batch& batch,
                          const StepBands& bands, std::uint32_t firstInstance,
                          std::uint32_t instances);

    stratus::Device& device_;
    Shader surface_;
    Shader layered_;
    Shader shadow_;
    GpuShader plantVertex_;
    GpuShader skyVertex_;
    GpuShader skyPixel_;
    GpuShader rainPixel_;
    std::uint32_t samples_ = 0;
    std::uint32_t shadowSize_ = 0;
    float shadowReach_ = 0;
    unsigned mirrorSteps_ = 0;
    GpuPipeline sky_;
    GpuPipeline openSky_;
    GpuPipeline rain_;
    GpuPipeline shadowPipeline_;
    GpuPipeline slimShadowPipeline_;
    std::map<SurfaceKind, GpuPipeline> surfaces_;
    GpuSampler repeat_;
    GpuSampler clamp_;
    WrapSamplers wraps_;
    std::array<GpuTexture, 5> blanks_;
    GpuTexture shadowDistances_;
    GpuTexture shadowDepth_;
    stratus::BufferSlice frame_;
    stratus::BufferSlice lamps_;
    stratus::BufferSlice cells_;
    stratus::BufferSlice domeTones_;
    SkyDome dome_;
    WaterLayer water_;
    GpuBuffer waterTones_;
    stratus::BufferSlice instances_;
    PropDraws draws_;
    bool isLit_ = false;
    bool rains_ = false;
    bool isOpen_ = false;
};

}  // namespace stageforge
