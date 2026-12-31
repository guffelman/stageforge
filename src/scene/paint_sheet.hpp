#pragma once

#include <array>
#include <string_view>
#include <vector>

#include "scene/model_paint.hpp"
#include "scene/paint_shape.hpp"
#include "stagekit/utility/names.hpp"

namespace stageforge {

enum class PaintAction { Paint, Erase, Fill, Pick };
inline constexpr std::array<std::string_view, 4> kPaintActionNames{"paint", "erase", "fill",
                                                                   "pick"};
[[nodiscard]] inline PaintAction readPaintAction(std::string_view name) {
    return stagekit::fromName<PaintAction>(kPaintActionNames, "paint tool", name);
}
[[nodiscard]] constexpr std::string_view nameOf(PaintAction value) {
    return kPaintActionNames[static_cast<std::size_t>(value)];
}

struct PaintBrush {
    PaintAction action = PaintAction::Paint;
    stagekit::Color color{224, 60, 49, 255};
    std::uint8_t parts = kPaintsColor;
    float radius = 0;
    float strength = 1;
    float softness = 0.5F;
    bool addsCorners = false;
    bool staysOnMaterial = false;
};

class PaintSheet {
public:
    explicit PaintSheet(const PaintSource& source);

    void load(const ModelPaint& paint);
    void begin(const PaintBrush& brush, const PaintHit& at);
    void dab(const PaintHit& at);
    void fill(const PaintBrush& brush, std::uint32_t group);
    void clear();

    [[nodiscard]] const PaintShape& shape() const { return shape_; }
    [[nodiscard]] const std::vector<PaintGroup>& groups() const { return groups_; }
    [[nodiscard]] stagekit::Color colorAt(const PaintHit& at) const;
    [[nodiscard]] bool isPainted(std::uint32_t group) const;
    [[nodiscard]] bool isFull() const { return splits_.size() >= room_; }
    [[nodiscard]] ModelPaint paint() const;

private:
    struct Corner {
        stagekit::Color original{};
        stagekit::Color color{};
        stagekit::Color before{};
        float cover = 0;
    };

    void split(std::uint32_t edge);
    void addCorners(const PaintHit& at);
    void cover(std::uint32_t corner, float amount, std::uint8_t parts);
    [[nodiscard]] bool reaches(std::uint32_t triangle, const PaintHit& at) const;
    [[nodiscard]] float coverAt(float distance) const;
    [[nodiscard]] std::uint8_t partsOf(const Corner& corner) const;

    std::uint64_t mark_;
    std::size_t room_;
    PaintShape shape_;
    std::vector<PaintGroup> groups_;
    std::vector<Corner> corners_;
    std::size_t originals_;
    std::vector<std::uint32_t> splits_;
    PaintBrush brush_;
    std::uint32_t startGroup_ = 0;
};

}  // namespace stageforge
