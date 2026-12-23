#pragma once

#include <optional>
#include <vector>

#include "assets/sky_models.hpp"
#include "render/instance.hpp"
#include "render/mesh.hpp"
#include "scene/camera.hpp"
#include "scene/lighting.hpp"

namespace stageforge {

struct SkyFrame {
    const RoomLight& light;
    const CameraView& camera;
    float seconds = 0;
};

struct SkyLayer {
    const Mesh* mesh = nullptr;
    Instance place;
};

class Sky {
public:
    Sky(SDL_GPUDevice* device, const SkyData& data);

    void update(SDL_GPUCommandBuffer* commands, const SkyFrame& frame);
    [[nodiscard]] std::vector<SkyLayer> layers(const SkyFrame& frame) const;

private:
    void setColors(const RoomLight& light);
    void moveClouds(const SkyFrame& frame);

    Mesh dome_;
    Mesh haze_;
    Mesh clouds_;
    std::optional<Mesh> sun_;
    std::vector<VertexMaterial> cloudMaterials_;
    float seconds_ = 0;
    float drift_ = 0;
};

}  // namespace stageforge
