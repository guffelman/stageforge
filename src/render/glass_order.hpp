#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "render/mesh.hpp"
#include "scene/camera.hpp"
#include "scene/instance.hpp"

namespace stageforge {

struct GlassDraw {
    const Mesh* mesh = nullptr;
    std::uint32_t batch = 0;
    std::uint32_t firstInstance = 0;
    std::uint32_t instanceCount = 0;
    StepBands bands;
};

class GlassOrder {
public:
    explicit GlassOrder(const CameraView& camera) : camera_(camera) {}

    void add(const Mesh& mesh, const Instance& instance, const stagekit::Bounds& bounds,
             float sight);
    [[nodiscard]] std::vector<GlassDraw> finish(std::vector<Instance>& instances);

private:
    struct Pane {
        float distance = 0;
        const Mesh* mesh = nullptr;
        std::uint32_t batch = 0;
        std::size_t instance = 0;
        float sight = 1;
    };

    const CameraView& camera_;
    std::vector<Pane> panes_;
    std::vector<Instance> placed_;
};

}  // namespace stageforge
