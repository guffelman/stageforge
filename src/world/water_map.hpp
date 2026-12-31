#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

#include "stagekit/utility/math.hpp"
#include "utility/float4.hpp"
#include "world/water_grid.hpp"
#include "world/world_info.hpp"

namespace stageforge {

class WaterMap {
public:
    bool look(const std::shared_ptr<const WorldInfo>& world, const stagekit::Vec3& eye,
              const stagekit::Vec3& origin);

    [[nodiscard]] std::span<const Float4> cells() const { return cells_; }

private:
    static constexpr std::size_t kLevels = 5;
    struct Level {
        std::array<int, 2> corner{};
        bool isMade = false;
    };
    struct Painted {
        const WorldWater* water = nullptr;
        stagekit::Bounds area;
    };

    void open();
    void fill(std::size_t level, const WaterGrid& grid);
    void color(std::span<Float4> cells, std::span<const std::int32_t> waters, const WaterGrid& grid,
               int block) const;

    std::shared_ptr<const WorldInfo> world_;
    stagekit::Vec3 origin_;
    std::array<Level, kLevels> levels_;
    std::vector<Painted> waters_;
    std::vector<Float4> cells_;
};

}  // namespace stageforge
