#include "scene/wind.hpp"

#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

namespace stageforge {
namespace {

constexpr float kDriftPerSecond = 0.0014F * 30;
constexpr float kQuarter = std::numbers::pi_v<float> / 2;
constexpr float kCloudTurn = kQuarter * 1.5F;
constexpr std::array<float, 8> kHeadings{0, 0, -kQuarter, 0, kQuarter, 2 * kQuarter, 0, 0};
constexpr std::array<float, 4> kStrengths{0.3F, 0.6F, 0.9F, 0};
constexpr std::uint32_t kSameHeading = 7;
constexpr std::uint32_t kSameStrength = 3;

}  // namespace

Wind Wind::of(const stagekit::Layout& room) {
    std::uint32_t heading = 0;
    std::uint32_t strength = 0;
    if (const auto* settings = room.find("FILI")) {
        const auto flags = stagekit::Reader(settings->data).at<std::uint32_t>(0);
        heading = flags >> 15U & 7U;
        strength = flags >> 18U & 3U;
    }
    if (const auto* bank = room.find("LBNK"); bank != nullptr && bank->count > 0) {
        const std::uint32_t flags = stagekit::Reader(bank->data).at<std::uint8_t>(2);
        if (const std::uint32_t value = flags >> 3U & 7U; value != kSameHeading) {
            heading = value;
        }
        if (const std::uint32_t value = flags >> 6U & 3U; value != kSameStrength) {
            strength = value;
        }
    }
    return {kHeadings[heading], kStrengths[strength]};
}

stagekit::Vec2 Wind::cloudDrift() const {
    const float angle = heading + kCloudTurn;
    const float speed = strength * kDriftPerSecond;
    return {std::sin(angle) * speed, std::cos(angle) * speed};
}

}  // namespace stageforge
