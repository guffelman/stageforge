#include "render/mesh.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>

namespace stageforge {
namespace {

Gpu<SDL_GPUTransferBuffer> uploadBuffer(SDL_GPUDevice* device, const void* data, std::size_t size) {
    SDL_GPUTransferBufferCreateInfo info{};
    info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    info.size = static_cast<Uint32>(size);
    auto out = owned(device, SDL_CreateGPUTransferBuffer(device, &info));
    void* target = SDL_MapGPUTransferBuffer(device, out.get(), false);
    if (target == nullptr) {
        stagekit::fail("graphics: {}", SDL_GetError());
    }
    std::memcpy(target, data, size);
    SDL_UnmapGPUTransferBuffer(device, out.get());
    return out;
}

}  // namespace

Gpu<SDL_GPUTexture> uploadImage(SDL_GPUDevice* device, SDL_GPUCommandBuffer* commands,
                                const stagekit::Image& image) {
    SDL_GPUTextureCreateInfo info{};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
    info.width = static_cast<Uint32>(image.width);
    info.height = static_cast<Uint32>(image.height);
    info.layer_count_or_depth = 1;
    info.num_levels = static_cast<Uint32>(std::bit_width(std::max(info.width, info.height)));
    auto out = owned(device, SDL_CreateGPUTexture(device, &info));
    const auto data = uploadBuffer(device, image.pixels.data(), image.pixels.size() * 4);
    SDL_GPUCopyPass* pass = SDL_BeginGPUCopyPass(commands);
    SDL_GPUTextureTransferInfo from{};
    from.transfer_buffer = data.get();
    SDL_GPUTextureRegion to{};
    to.texture = out.get();
    to.w = info.width;
    to.h = info.height;
    to.d = 1;
    SDL_UploadToGPUTexture(pass, &from, &to, false);
    SDL_EndGPUCopyPass(pass);
    if (info.num_levels > 1) {
        SDL_GenerateMipmapsForGPUTexture(commands, out.get());
    }
    return out;
}

Mesh::Mesh(SDL_GPUDevice* device, const MeshData& data)
    : vertices_(device, SDL_GPU_BUFFERUSAGE_VERTEX),
      vertexMaterialBuffer_(device, SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ),
      pixelMaterialBuffer_(device, SDL_GPU_BUFFERUSAGE_GRAPHICS_STORAGE_READ),
      batches_(data.batches),
      vertexMaterials_(data.vertexMaterials),
      pixelMaterials_(data.pixelMaterials),
      uvAnimations_(data.uvAnimations),
      clouds_(data.clouds),
      drift_(data.cloudDrift) {
    SDL_GPUCommandBuffer* commands = SDL_AcquireGPUCommandBuffer(device);
    vertices_.upload<MeshVertex>(commands, data.vertices);
    uploadVertexMaterials(commands);
    uploadPixelMaterials(commands);
    for (const stagekit::Image& image : data.images) {
        images_.push_back(uploadImage(device, commands, image));
    }
    SDL_SubmitGPUCommandBuffer(commands);
}

void Mesh::uploadVertexMaterials(SDL_GPUCommandBuffer* commands) {
    vertexMaterialBuffer_.upload<VertexMaterial>(commands, vertexMaterials_);
}

void Mesh::uploadPixelMaterials(SDL_GPUCommandBuffer* commands) {
    pixelMaterialBuffer_.upload<PixelMaterial>(commands, pixelMaterials_);
}

void Mesh::animate(SDL_GPUCommandBuffer* commands, float seconds) {
    if (!animated()) {
        return;
    }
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
    uploadVertexMaterials(commands);
}

}  // namespace stageforge
