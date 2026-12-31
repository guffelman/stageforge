#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string_view>

namespace stageforge {

enum class Quality : std::uint8_t { Low, Medium, High, Extreme };

struct QualityStep {
    std::string_view name;
    int scale = 100;
    std::uint32_t samples = 4;
    std::uint32_t shadowSize = 2048;
    float shadowReach = 18000;
    float lines = 2000;
    int mostPixels = 8192;
    float detail = 1;
    std::size_t firstStep = 0;
    unsigned memoryShare = 12;
    unsigned stills = 8;
    unsigned mirrorSteps = 32;
    bool blooms = true;
};

inline constexpr std::array<QualityStep, 4> kQualitySteps{{
    {.name = "low",
     .scale = 50,
     .samples = 1,
     .shadowSize = 0,
     .shadowReach = 0,
     .lines = 500,
     .mostPixels = 512,
     .detail = 0.4F,
     .firstStep = 1,
     .memoryShare = 48,
     .stills = 8,
     .mirrorSteps = 0,
     .blooms = false},
    {.name = "medium",
     .scale = 75,
     .samples = 2,
     .shadowSize = 1024,
     .shadowReach = 12000,
     .lines = 1000,
     .mostPixels = 2048,
     .detail = 0.7F,
     .memoryShare = 24,
     .stills = 8,
     .mirrorSteps = 16},
    {.name = "high"},
    {.name = "extreme",
     .shadowSize = 4096,
     .shadowReach = 24000,
     .lines = 3000,
     .memoryShare = 6,
     .stills = 16,
     .mirrorSteps = 64},
}};

inline constexpr Quality kUsualQuality = Quality::High;
inline constexpr int kLeastScale = 25;
inline constexpr int kMostScale = 200;

[[nodiscard]] constexpr const QualityStep& stepOf(Quality quality) {
    return kQualitySteps[static_cast<std::size_t>(quality)];
}
[[nodiscard]] Quality readQuality(std::string_view name);
[[nodiscard]] int readScale(int percent);

class ViewQuality {
public:
    struct Size {
        std::uint32_t width = 0;
        std::uint32_t height = 0;
        bool operator==(const Size&) const = default;
    };

    explicit ViewQuality(std::filesystem::path file);

    void choose(Quality quality);
    void setScale(std::optional<int> percent);
    void use(std::optional<Quality> quality, std::optional<int> percent);
    void see(const Size& drawn) { drawn_ = drawn; }

    [[nodiscard]] Quality quality() const { return quality_; }
    [[nodiscard]] const QualityStep& step() const { return stepOf(quality_); }
    [[nodiscard]] int scale() const { return scale_.value_or(step().scale); }
    [[nodiscard]] bool hasOwnScale() const { return scale_.has_value(); }
    [[nodiscard]] const Size& drawn() const { return drawn_; }

private:
    void save() const;

    std::filesystem::path file_;
    Quality quality_ = kUsualQuality;
    std::optional<int> scale_;
    Size drawn_;
};

}  // namespace stageforge
