#include "render/mesh.hpp"

#include <algorithm>
#include <cmath>
#include <span>

#include "render/layer_rules.hpp"

namespace stageforge {

using stratus::BufferUsage;

namespace {

constexpr float kStepBlend = 0.1F;

}  // namespace

Mesh::Mesh(Pictures& pictures, const MeshData& data)
    : isShort_(fitsShort(data)),
      slimVertices_(
          makeBuffer<SlimVertex>(pictures.device(), slimVertices(data), BufferUsage::Vertex)),
      vertices_(makeBuffer<MeshVertex>(pictures.device(),
                                       std::span(data.vertices).subspan(data.slimCount),
                                       BufferUsage::Vertex)),
      keptVertexMaterials_(makeBuffer<VertexMaterial>(pictures.device(), data.vertexMaterials,
                                                      BufferUsage::Storage)),
      keptPixelMaterials_(
          makeBuffer<PixelMaterial>(pictures.device(), data.pixelMaterials, BufferUsage::Storage)),
      layerRules_(
          makeBuffer<std::uint32_t>(pictures.device(), ruleWords(data), BufferUsage::Storage)),
      vertexMaterialSlice_{keptVertexMaterials_.get()},
      pixelMaterialSlice_{keptPixelMaterials_.get()},
      batches_(data.batches),
      steps_(data.steps),
      vertexMaterials_(data.vertexMaterials),
      pixelMaterials_(data.pixelMaterials),
      uvAnimations_(data.uvAnimations),
      clouds_(data.clouds),
      drift_(data.cloudDrift),
      hasGlass_(std::ranges::any_of(
          data.batches, [](const Batch& batch) { return batch.finish.layer == Layer::Glass; })) {
    if (isShort_) {
        const ShortTriangles triangles = shortTriangles(data);
        triangles_ =
            makeBuffer<std::uint16_t>(pictures.device(), triangles.corners, BufferUsage::Index);
        for (std::size_t batch = 0; batch < batches_.size(); ++batch) {
            batches_[batch].firstVertex = triangles.firstVertices[batch];
        }
    } else {
        triangles_ =
            makeBuffer<std::uint32_t>(pictures.device(), data.triangles, BufferUsage::Index);
        for (Batch& batch : batches_) {
            batch.firstVertex = startOf(data, batch);
        }
    }
    std::uint32_t rule = 0;
    for (Batch& batch : batches_) {
        batch.layerRule = hasRule(batch) ? rule++ : 0;
        batch.layerImages = layerImagesOf(batch);
    }
    for (std::size_t index = 0; index < data.images.size(); ++index) {
        images_.push_back(pictures.share(data, index));
    }
}

StepBands Mesh::bandsOf(std::size_t step, float sight) const {
    const auto bandAt = [&](std::size_t end) {
        const float farthest = steps_[end] * sight;
        return std::array{farthest * (1 - kStepBlend), farthest};
    };
    StepBands out;
    if (step > 0) {
        out.arriving = bandAt(step - 1);
    }
    if (step + 1 < stepCount()) {
        out.leaving = bandAt(step);
    }
    return out;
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
