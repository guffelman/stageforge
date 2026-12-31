#include "world/land_borders.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kShoreCells = 1.5F;

class Shore {
public:
    Shore(const WaterColors& map, const OpenSea& sea)
        : map_(map),
          sea_(sea),
          stepX_(map.area.size().x / static_cast<float>(map.width)),
          stepZ_(map.area.size().z / static_cast<float>(map.height)) {}

    [[nodiscard]] float step() const { return std::fmin(stepX_, stepZ_) / 2; }
    [[nodiscard]] bool isLand(const Vec3& at) const {
        const auto x = static_cast<int>(std::floor((at.x - map_.area.low.x) / stepX_));
        const auto z = static_cast<int>(std::floor((at.z - map_.area.low.z) / stepZ_));
        if (x < 0 || x >= map_.width || z < 0 || z >= map_.height) {
            return false;
        }
        const std::size_t cell =
            static_cast<std::size_t>(z) * static_cast<std::size_t>(map_.width) +
            static_cast<std::size_t>(x);
        return sea_.fromLand[cell] <= kShoreCells * std::fmax(stepX_, stepZ_);
    }

private:
    const WaterColors& map_;
    const OpenSea& sea_;
    float stepX_;
    float stepZ_;
};

class LandLines {
public:
    explicit LandLines(const Shore& shore) : shore_(shore) {}

    void add(const Vec3& from, const Vec3& to) {
        const Vec3 way = to - from;
        const int steps =
            std::max(1, static_cast<int>(std::ceil(std::hypot(way.x, way.z) / shore_.step())));
        Vec3 last = from;
        if (line_.empty() && shore_.isLand(from)) {
            line_.push_back(from);
        }
        for (int at = 1; at <= steps; ++at) {
            const Vec3 now = from + way * (static_cast<float>(at) / static_cast<float>(steps));
            const bool isLand = shore_.isLand(now);
            if (isLand && line_.empty()) {
                line_.push_back(now);
            } else if (!isLand && !line_.empty()) {
                line_.push_back(last);
                end();
            }
            last = now;
        }
        if (!line_.empty()) {
            line_.push_back(to);
        }
    }
    void end() {
        if (line_.size() > 1) {
            lines_.push_back(std::move(line_));
        }
        line_.clear();
    }
    [[nodiscard]] std::vector<BorderLine> take() { return std::move(lines_); }

private:
    const Shore& shore_;
    std::vector<BorderLine> lines_;
    BorderLine line_;
};

}  // namespace

std::vector<BorderLine> bordersOnLand(const std::vector<BorderLine>& outlines,
                                      const WorldInfo& world) {
    std::vector<BorderLine> closed = outlines;
    for (BorderLine& outline : closed) {
        if (!outline.empty()) {
            outline.push_back(outline.front());
        }
    }
    if (!world.openSea || !world.waterColors) {
        return closed;
    }
    const Shore shore(*world.waterColors, *world.openSea);
    LandLines lines(shore);
    for (const BorderLine& outline : closed) {
        for (std::size_t at = 1; at < outline.size(); ++at) {
            lines.add(outline[at - 1], outline[at]);
        }
        lines.end();
    }
    return lines.take();
}

}  // namespace stageforge
