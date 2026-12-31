#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include "scene/place_light.hpp"
#include "utility/float4.hpp"

namespace stageforge {

class SkyDome {
public:
    bool look(const PlaceLight& light);

    static constexpr std::size_t kTones = std::size_t{48} * 32;

    [[nodiscard]] const std::vector<Float4>& tones() const { return tones_; }

private:
    std::shared_ptr<const AirTables> air_;
    stagekit::Vec3 toSun_;
    stagekit::Tone tint_{};
    float clouds_ = 0;
    float lux_ = 0;
    std::vector<Float4> tones_{Float4{}};
};

}  // namespace stageforge
