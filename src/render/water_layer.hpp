#pragma once

#include <memory>
#include <span>
#include <vector>

#include "render/pipeline.hpp"
#include "scene/camera.hpp"
#include "world/water_map.hpp"
#include "world/water_sheets.hpp"

namespace stageforge {

enum class WaterPass : std::uint8_t { Deep, Surface };

struct WaterView {
    std::shared_ptr<const WorldInfo> world;
    stagekit::Vec3 origin;
};

class WaterLayer {
public:
    explicit WaterLayer(stratus::Device& device);

    void prepare(const WaterView& view, const CameraView& camera, std::uint32_t samples,
                 stratus::TextureFormat color);
    [[nodiscard]] bool hasWater() const { return !sheets_.sheets.empty(); }
    [[nodiscard]] bool isSeen() const { return !seen_.empty(); }
    [[nodiscard]] bool isChanged() const { return isChanged_; }
    [[nodiscard]] std::span<const Float4> cells() const { return map_.cells(); }
    [[nodiscard]] stratus::PipelineHandle pipeline(WaterPass pass) const {
        return (pass == WaterPass::Deep ? deep_ : surface_).get();
    }
    void draw(stratus::CommandList& commands, WaterPass pass) const;

private:
    struct Run {
        std::uint32_t first = 0;
        std::uint32_t count = 0;
        float height = 0;
    };

    void findSeen(const CameraView& camera);
    [[nodiscard]] GpuPipeline makePipeline(const GpuShader& pixel, bool isSurface) const;

    stratus::Device& device_;
    GpuShader vertex_;
    GpuShader deepPixel_;
    GpuShader surfacePixel_;
    GpuPipeline deep_;
    GpuPipeline surface_;
    std::uint32_t samples_ = 0;
    stratus::TextureFormat color_ = kColorFormat;
    std::shared_ptr<const WorldInfo> world_;
    stagekit::Vec3 origin_;
    WaterMap map_;
    WaterSheets sheets_;
    GpuBuffer corners_;
    std::vector<Run> seen_;
    bool isChanged_ = false;
};

}  // namespace stageforge
