#pragma once

#include <array>
#include <cstddef>

namespace stageforge {

class PictureDemand {
public:
    void add(float uvAreaPerPixel, float pixels);
    [[nodiscard]] float side() const;

private:
    struct Step {
        float pixels = 0;
        float side = 0;
    };

    std::array<Step, 13> steps_;
};

}  // namespace stageforge
