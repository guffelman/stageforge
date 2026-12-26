#pragma once

#include <array>
#include <string>
#include <vector>

#include "scene/level.hpp"
#include "scene/wind.hpp"

namespace stageforge {

enum class Plant { Grass, WaterGrass, Flower, TallFlower };

inline constexpr std::array kPlants{Plant::Grass, Plant::WaterGrass, Plant::Flower,
                                    Plant::TallFlower};

struct Clump {
    Plant plant = Plant::Grass;
    stagekit::Vec3 position;
    stagekit::Vec3 scale{1, 1, 1};
    std::array<float, 3> ambient{};
    unsigned phase = 0;
};

[[nodiscard]] std::string plantKey(Plant plant);
[[nodiscard]] bool isPlant(const Object& object);
[[nodiscard]] std::vector<Clump> makeClumps(const Object& object);
[[nodiscard]] std::vector<stagekit::Matrix> swayPoses(Plant plant, float seconds, const Wind& wind);

}  // namespace stageforge
