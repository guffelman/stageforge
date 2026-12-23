#pragma once

#include <vector>

#include "assets/room_mesh.hpp"
#include "render/gpu.hpp"
#include "render/gpu_buffer.hpp"

namespace stageforge {

class Mesh {
public:
    Mesh(SDL_GPUDevice* device, const MeshData& data);

    void animate(SDL_GPUCommandBuffer* commands, float seconds);
    void uploadVertexMaterials(SDL_GPUCommandBuffer* commands);
    void uploadPixelMaterials(SDL_GPUCommandBuffer* commands);
    [[nodiscard]] PixelMaterial& pixelMaterial(std::size_t material) {
        return pixelMaterials_.at(material);
    }
    [[nodiscard]] std::size_t materialCount() const { return pixelMaterials_.size(); }
    [[nodiscard]] VertexMaterial& vertexMaterial(std::size_t material) {
        return vertexMaterials_.at(material);
    }

    [[nodiscard]] SDL_GPUBuffer* vertices() const { return vertices_.get(); }
    [[nodiscard]] SDL_GPUBuffer* vertexMaterialBuffer() const {
        return vertexMaterialBuffer_.get();
    }
    [[nodiscard]] SDL_GPUBuffer* pixelMaterialBuffer() const { return pixelMaterialBuffer_.get(); }
    [[nodiscard]] const std::vector<Batch>& batches() const { return batches_; }
    [[nodiscard]] SDL_GPUTexture* image(const TextureRef& texture) const {
        return texture.image ? images_[*texture.image].get() : nullptr;
    }
    [[nodiscard]] bool animated() const { return !uvAnimations_.empty() || !clouds_.empty(); }

private:
    GpuBuffer vertices_;
    GpuBuffer vertexMaterialBuffer_;
    GpuBuffer pixelMaterialBuffer_;
    std::vector<Gpu<SDL_GPUTexture>> images_;
    std::vector<Batch> batches_;
    std::vector<VertexMaterial> vertexMaterials_;
    std::vector<PixelMaterial> pixelMaterials_;
    std::vector<UvAnimation> uvAnimations_;
    std::vector<std::size_t> clouds_;
    stagekit::Vec2 drift_;
};

[[nodiscard]] Gpu<SDL_GPUTexture> uploadImage(SDL_GPUDevice* device, SDL_GPUCommandBuffer* commands,
                                              const stagekit::Image& image);

}  // namespace stageforge
