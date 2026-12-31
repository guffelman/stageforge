#pragma once

#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "scene/camera.hpp"
#include "stagekit/utility/vertex.hpp"

namespace stageforge {

inline constexpr std::uint32_t kTriangleCorners = 3;

enum class SeenSide : std::uint8_t { Both, CounterClockwise, Clockwise };

struct PaintGroup {
    std::string name;
    SeenSide side = SeenSide::Both;
    std::uint8_t takes = 0;
    std::string note;
};

struct PaintSource {
    std::uint64_t shape = 0;
    std::vector<stagekit::Vec3> points;
    std::vector<stagekit::Color> colors;
    std::vector<std::uint16_t> matrixOf;
    std::vector<std::uint32_t> groupOf;
    std::vector<PaintGroup> groups;
    std::size_t roomForSplits = 0;
};

struct PaintHit {
    std::uint32_t triangle = 0;
    stagekit::Vec3 point;
    stagekit::Vec3 normal;
};

class PaintShape {
public:
    explicit PaintShape(const PaintSource& source);

    std::vector<std::uint32_t> split(std::uint32_t edge);

    [[nodiscard]] std::uint32_t size() const { return static_cast<std::uint32_t>(sides_.size()); }
    [[nodiscard]] std::uint32_t group(std::uint32_t triangle) const { return groups_[triangle]; }
    [[nodiscard]] const stagekit::Vec3& point(std::uint32_t corner) const {
        return points_[welded_[corner]];
    }
    [[nodiscard]] bool faces(std::uint32_t triangle, const stagekit::Vec3& way) const;
    [[nodiscard]] float distance(std::uint32_t triangle, const stagekit::Vec3& from) const;
    [[nodiscard]] std::optional<std::uint32_t> edgeToSplit(std::uint32_t triangle,
                                                           float longest) const;
    [[nodiscard]] std::optional<PaintHit> hit(const Ray& ray) const;
    [[nodiscard]] std::array<float, 3> shares(std::uint32_t triangle,
                                              const stagekit::Vec3& at) const;

private:
    using Edge = std::pair<std::uint32_t, std::uint32_t>;

    [[nodiscard]] Edge edgeOf(std::uint32_t triangle, std::uint32_t from) const;
    [[nodiscard]] bool isFlat(std::uint32_t triangle) const;
    [[nodiscard]] std::uint32_t cornerFrom(std::uint32_t triangle, const Edge& edge) const;
    [[nodiscard]] std::vector<std::uint32_t> sharing(const Edge& edge) const;
    [[nodiscard]] bool canSplit(const Edge& edge) const;
    [[nodiscard]] std::array<stagekit::Vec3, 3> corners(std::uint32_t triangle) const;
    [[nodiscard]] stagekit::Vec3 normal(std::uint32_t triangle) const;
    void link(std::uint32_t triangle);
    void unlink(std::uint32_t triangle);

    std::vector<stagekit::Vec3> points_;
    std::vector<std::uint32_t> welded_;
    std::vector<std::uint16_t> matrices_;
    std::vector<std::uint32_t> groups_;
    std::vector<SeenSide> sides_;
    std::map<Edge, std::vector<std::uint32_t>> edges_;
};

}  // namespace stageforge
