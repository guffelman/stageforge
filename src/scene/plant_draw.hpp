#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "stagekit/utility/math.hpp"

namespace stageforge {

inline constexpr float kPlantFade = 0.15F;

struct PlantPiece {
    std::uint32_t across = 0;
    std::uint32_t rise = 0;
    std::uint32_t shape = 0;
    std::uint32_t look = 0;
};

struct PlantPatch {
    std::string model;
    stagekit::Bounds box;
    std::array<float, 2> sizes{1, 1};
    float nearest = 0;
    float fadeFrom = 0;
    float farthest = 0;
    std::uint32_t first = 0;
    std::uint32_t count = 0;
};

struct PlantBlock {
    std::uint32_t region = 0;
    std::vector<PlantPatch> patches;
    std::vector<PlantPiece> pieces;
    std::vector<std::string> problems;

    [[nodiscard]] std::size_t bytes() const { return pieces.size() * sizeof(PlantPiece); }
};

struct PlantDraw {
    std::uint32_t region = 0;
    PlantPatch patch;
};

}  // namespace stageforge
