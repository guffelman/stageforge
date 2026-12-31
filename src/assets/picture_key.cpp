#include "assets/picture_key.hpp"

#include <functional>
#include <span>
#include <string_view>

namespace stageforge {

std::size_t contentOf(const stagekit::Image& image) {
    const auto bytes = std::as_bytes(std::span(image.pixels));
    return std::hash<std::string_view>{}(
        {reinterpret_cast<const char*>(bytes.data()), bytes.size()});
}

bool isStreamed(const MeshData& mesh, std::size_t index) {
    return index < mesh.sources.size() && !mesh.sources[index].key.empty();
}

PictureKey pictureKey(const MeshData& mesh, std::size_t index) {
    if (isStreamed(mesh, index)) {
        return {.isExact = mesh.exactImages.contains(index), .name = mesh.sources[index].key};
    }
    const stagekit::Image& image = mesh.images[index];
    return {image.width,
            image.height,
            index < mesh.imageContents.size() ? mesh.imageContents[index] : contentOf(image),
            mesh.exactImages.contains(index),
            mesh.cutImages.contains(index),
            {}};
}

}  // namespace stageforge
