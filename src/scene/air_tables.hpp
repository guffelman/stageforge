#pragma once

#include <cstddef>
#include <vector>

#include "stagekit/plugin/weather.hpp"

namespace stageforge {

class AirTables {
public:
    explicit AirTables(const stagekit::Air& air);

    [[nodiscard]] stagekit::Tone lightLeft(float height, float rise) const;
    [[nodiscard]] stagekit::Tone again(float height, float rise) const;
    [[nodiscard]] stagekit::Tone sky(const stagekit::Vec3& direction,
                                     const stagekit::Vec3& toLight) const;
    [[nodiscard]] const stagekit::Air& air() const { return air_; }

private:
    struct Air {
        stagekit::Tone thin{};
        stagekit::Tone haze{};
        stagekit::Tone lost{};
    };
    struct Gathered {
        stagekit::Tone light{};
        stagekit::Tone share{};
    };
    struct Table {
        std::size_t wide = 0;
        std::size_t high = 0;
        std::vector<stagekit::Tone> values;

        [[nodiscard]] stagekit::Tone at(float across, float up) const;
    };

    [[nodiscard]] Air airAt(float height) const;
    [[nodiscard]] float wayOut(float height, float rise) const;
    [[nodiscard]] bool meetsGround(float height, float rise) const;
    [[nodiscard]] stagekit::Tone leftAlong(float height, float rise, float way) const;
    [[nodiscard]] Table lightTable() const;
    [[nodiscard]] Table againTable() const;
    [[nodiscard]] Gathered gather(float height, const stagekit::Vec3& direction,
                                  const stagekit::Vec3& toLight) const;

    stagekit::Air air_;
    Table light_;
    Table again_;
};

}  // namespace stageforge
