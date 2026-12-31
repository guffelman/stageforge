#include "render/gpu.hpp"

namespace stageforge {

GpuTexture renderTarget(stratus::Device& device, stratus::TextureFormat format, std::uint32_t width,
                        std::uint32_t height, std::uint32_t samples, bool isPassing) {
    return {device,
            device.createTexture({.format = format,
                                  .width = width,
                                  .height = height,
                                  .renderTarget = true,
                                  .samples = samples,
                                  .memoryless = isPassing}),
            "render target"};
}

}  // namespace stageforge
