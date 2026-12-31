#include "render/mesh.hpp"

#include <cmath>

namespace stageforge {

using stratus::BufferUsage;

Mesh::Mesh(Pictures& pictures, const MeshData& data)
    : vertices_(makeBuffer<MeshVertex>(pictures.device(), data.vertices, BufferUsage::Vertex)),
      triangles_(makeBuffer<std::uint32_t>(pictures.device(), data.triangles, BufferUsage::Index)),
      keptVertexMaterials_(makeBuffer<VertexMaterial>(pictures.device(), data.vertexMaterials,
                                                      BufferUsage::Storage)),
      keptPixelMaterials_(
          makeBuffer<PixelMaterial>(pictures.device(), data.pixelMaterials, BufferUsage::Storage)),
      vertexMaterialSlice_{keptVertexMaterials_.get()},
      pixelMaterialSlice_{keptPixelMaterials_.get()},
      batches_(data.batches),
      vertexMaterials_(data.vertexMaterials),
      pixelMaterials_(data.pixelMaterials),
      uvAnimations_(data.uvAnimations),
      clouds_(data.clouds),
      drift_(data.cloudDrift) {
    for (const stagekit::Image& image : data.images) {
        images_.push_back(pictures.share(image));
    }
}

void Mesh::writeVertexMaterials(stratus::CommandList& commands) {
    vertexMaterialSlice_ =
        frameData<VertexMaterial>(commands, vertexMaterials_, BufferUsage::Storage);
}

void Mesh::writePixelMaterials(stratus::CommandList& commands) {
    pixelMaterialSlice_ = frameData<PixelMaterial>(commands, pixelMaterials_, BufferUsage::Storage);
}

void Mesh::animate(float seconds) {
    for (const UvAnimation& animation : uvAnimations_) {
        const float frame = animation.playback.frameAt(seconds);
        for (std::size_t index = 0; index < animation.targets.size(); ++index) {
            const auto& target = animation.targets[index];
            vertexMaterials_[animation.materials[index]].setMatrix(
                target.matrix, stagekit::TextureAnimation::at(target, frame));
        }
    }
    const stagekit::Vec2 offset{std::fmod(drift_.u * seconds, 1.0F),
                                std::fmod(drift_.v * seconds, 1.0F)};
    for (const std::size_t material : clouds_) {
        vertexMaterials_[material].setOffset(kCloudShadowMatrix, offset);
    }
}

}  // namespace stageforge
