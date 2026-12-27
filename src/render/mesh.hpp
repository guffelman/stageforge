#pragma once

#include <memory>
#include <vector>

#include "assets/room_mesh.hpp"
#include "render/gpu.hpp"
#include "render/pictures.hpp"

namespace stageforge {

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

    [[nodiscard]] stratus::BufferHandle vertices() const { return vertices_.get(); }
    [[nodiscard]] stratus::BufferHandle triangles() const { return triangles_.get(); }
    [[nodiscard]] const stratus::BufferSlice& vertexMaterialSlice() const {
        return vertexMaterialSlice_;
    }
    [[nodiscard]] const stratus::BufferSlice& pixelMaterialSlice() const {
        return pixelMaterialSlice_;
    }
    [[nodiscard]] const std::vector<Batch>& batches() const { return batches_; }
    [[nodiscard]] stratus::TextureHandle image(const TextureRef& texture) const {
        return texture.image ? images_[*texture.image]->get() : stratus::TextureHandle{};
    }
    [[nodiscard]] bool animated() const { return !uvAnimations_.empty() || !clouds_.empty(); }

private:
    GpuBuffer vertices_;
    GpuBuffer triangles_;
    GpuBuffer keptVertexMaterials_;
    GpuBuffer keptPixelMaterials_;
    stratus::BufferSlice vertexMaterialSlice_;
    stratus::BufferSlice pixelMaterialSlice_;
    std::vector<std::shared_ptr<const GpuTexture>> images_;
    std::vector<Batch> batches_;
    std::vector<VertexMaterial> vertexMaterials_;
    std::vector<PixelMaterial> pixelMaterials_;
    std::vector<UvAnimation> uvAnimations_;
    std::vector<std::size_t> clouds_;
    stagekit::Vec2 drift_;
};

}  // namespace stageforge
