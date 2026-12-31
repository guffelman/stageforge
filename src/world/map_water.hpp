#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

#include "assets/sketch.hpp"
#include "scene/place.hpp"
#include "world/map_grid.hpp"
#include "world/world_info.hpp"

namespace stageforge {

class MapWater final : public IWaterSheet {
public:
    MapWater(std::shared_ptr<const OpenPlace> place, const MapSquare& square, int samples);

    [[nodiscard]] bool empty() const { return isEmpty_; }
    [[nodiscard]] std::optional<float> height(int x, int y) const override;
    [[nodiscard]] WaterTone tone(int x, int y, float path) const override;
    [[nodiscard]] bool colorsModels() const override { return world_->waterColors.has_value(); }

private:
    void put(int x, int y, std::uint32_t water);
    [[nodiscard]] std::uint32_t at(int x, int y) const;

    std::shared_ptr<const OpenPlace> place_;
    const WorldInfo* world_ = nullptr;
    MapSquare square_;
    int samples_ = 0;
    float step_ = 1;
    std::vector<std::uint32_t> waters_;
    bool isEmpty_ = true;
};

[[nodiscard]] MapSquare seaSquare(const MapSquare& whole);
[[nodiscard]] stagekit::Image seaPicture(const WorldInfo& world, const MapSquare& square);
[[nodiscard]] std::uint64_t landKey(const WorldInfo& world);
[[nodiscard]] std::uint64_t waterKey(const WorldInfo& world);

}  // namespace stageforge
