#pragma once

#include <compare>
#include <cstddef>
#include <string>

#include "assets/room_mesh.hpp"

namespace stageforge {

struct PictureKey {
    int width = 0;
    int height = 0;
    std::size_t content = 0;
    bool isExact = false;
    bool isCut = false;
    std::string name;
    auto operator<=>(const PictureKey&) const = default;
};

[[nodiscard]] std::size_t contentOf(const stagekit::Image& image);
[[nodiscard]] bool isStreamed(const MeshData& mesh, std::size_t index);
[[nodiscard]] PictureKey pictureKey(const MeshData& mesh, std::size_t index);

}  // namespace stageforge
