#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <vector>

#include "assets/room_mesh.hpp"
#include "assets/surface_layers.hpp"

namespace stageforge {

struct LayerRule {
    std::array<float, 4> place{1, 1, 0, 0};
    std::array<float, 4> tints{};
    std::array<float, 4> height{};
    std::array<std::uint32_t, 4> marks{};
    std::array<float, 4> stepPlace{1, 1, 0, 0};
    std::array<float, 4> channels{};
    std::array<float, 4> weigh{};
};

struct LayersRule {
    std::array<LayerRule, kMostLayers> layers{};
    std::array<float, 4> weightPlace{1, 1, 0, 0};
    std::array<float, 4> tintPlace{1, 1, 0, 0};
    std::array<float, 4> channels{};
    std::array<float, 4> weigh{};
    std::array<std::uint32_t, 4> sets{};
    std::array<std::uint32_t, 4> marks{};
};

[[nodiscard]] bool hasRule(const Batch& batch);
[[nodiscard]] std::array<float, 4> placeOf(const LayerUv& uv);
[[nodiscard]] std::vector<std::size_t> layerImagesOf(const Batch& batch);
[[nodiscard]] LayersRule rulesOf(const Batch& batch);
[[nodiscard]] std::vector<std::uint32_t> ruleWords(const MeshData& mesh);

}  // namespace stageforge
