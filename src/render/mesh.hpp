#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <vector>

#include "assets/corner_pack.hpp"
#include "assets/room_mesh.hpp"
#include "render/gpu.hpp"
#include "render/pictures.hpp"

namespace stageforge {

struct StepBands {
    std::array<float, 2> arriving{-1, 0};
    std::array<float, 2> leaving{std::numeric_limits<float>::max() / 2,
                                 std::numeric_limits<float>::max()};

    [[nodiscard]] bool shows(float away) const { return away > arriving[0] && away <= leaving[1]; }
};

class Mesh {
public:
    Mesh(Pictures& pictures, const MeshData& data);

    void animate(float seconds);
    void writeVertexMaterials(stratus::CommandList& commands);
    void writePixelMaterials(stratus::CommandList& commands);
    [[nodiscard]] PixelMaterial& pixelMaterial(std::size_t material) {
        return pixelMaterials_.at(material);
    }
    [[nodiscard]] std::size_t materialCount() const { return pixelMaterials_.size(); }
    [[nodiscard]] VertexMaterial& vertexMaterial(std::size_t material) {
        return vertexMaterials_.at(material);
    }

    [[nodiscard]] stratus::BufferHandle vertices(Corners corners = Corners::Full) const {
        return corners == Corners::Slim ? slimVertices_.get() : vertices_.get();
    }
    [[nodiscard]] stratus::BufferHandle triangles() const { return triangles_.get(); }
    [[nodiscard]] stratus::IndexType triangleType() const {
        return isShort_ ? stratus::IndexType::Uint16 : stratus::IndexType::Uint32;
    }
    [[nodiscard]] Corners cornersOf(const Batch& batch) const {
        return slimVertices_ && !batch.layers && !batch.dirt && !batch.fade.height ? Corners::Slim
                                                                                   : Corners::Full;
    }
    [[nodiscard]] const stratus::BufferSlice& vertexMaterialSlice() const {
        return vertexMaterialSlice_;
    }
    [[nodiscard]] const stratus::BufferSlice& pixelMaterialSlice() const {
        return pixelMaterialSlice_;
    }
    [[nodiscard]] const std::vector<Batch>& batches() const { return batches_; }
    [[nodiscard]] stratus::TextureHandle image(std::optional<std::size_t> index) const {
        return index ? images_[*index]->texture.get() : stratus::TextureHandle{};
    }
    [[nodiscard]] stratus::BufferHandle layerRules() const { return layerRules_.get(); }
    [[nodiscard]] std::size_t stepCount() const { return std::max(steps_.size(), std::size_t{1}); }
    [[nodiscard]] StepBands bandsOf(std::size_t step, float sight) const;
    [[nodiscard]] bool hasGlass() const { return hasGlass_; }
    [[nodiscard]] bool animated() const { return !uvAnimations_.empty() || !clouds_.empty(); }

private:
    bool isShort_ = false;
    GpuBuffer slimVertices_;
    GpuBuffer vertices_;
    GpuBuffer triangles_;
    GpuBuffer keptVertexMaterials_;
    GpuBuffer keptPixelMaterials_;
    GpuBuffer layerRules_;
    stratus::BufferSlice vertexMaterialSlice_;
    stratus::BufferSlice pixelMaterialSlice_;
    std::vector<std::shared_ptr<const SharedPicture>> images_;
    std::vector<Batch> batches_;
    std::vector<float> steps_;
    std::vector<VertexMaterial> vertexMaterials_;
    std::vector<PixelMaterial> pixelMaterials_;
    std::vector<UvAnimation> uvAnimations_;
    std::vector<std::size_t> clouds_;
    stagekit::Vec2 drift_;
    bool hasGlass_ = false;
};

}  // namespace stageforge
