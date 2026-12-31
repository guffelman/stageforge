#pragma once

#include <cstdint>
#include <memory>
#include <nlohmann/json_fwd.hpp>
#include <vector>

#include "stagekit/utility/vertex.hpp"

namespace stageforge {

inline constexpr std::uint8_t kPaintsColor = 1;
inline constexpr std::uint8_t kPaintsAlpha = 2;
inline constexpr std::size_t kAlphaChannel = 3;
inline constexpr int kPaintVersion = 2;

struct PaintedCorner {
    std::uint32_t corner = 0;
    std::uint8_t parts = 0;
    stagekit::Color color{};
    bool operator==(const PaintedCorner&) const = default;
};

struct ModelPaint {
    int version = kPaintVersion;
    std::uint64_t shape = 0;
    std::vector<std::uint32_t> splits;
    std::vector<PaintedCorner> corners;
    bool operator==(const ModelPaint&) const = default;
};

using SharedPaint = std::shared_ptr<const ModelPaint>;

void checkFits(const ModelPaint& paint, std::uint64_t shape);
[[nodiscard]] nlohmann::json paintToJson(const ModelPaint& paint);
[[nodiscard]] ModelPaint readPaint(const nlohmann::json& in);

}  // namespace stageforge
