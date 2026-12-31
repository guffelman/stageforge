#include "scene/paint_sheet.hpp"

#include <algorithm>
#include <cmath>
#include <deque>
#include <optional>

#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using stagekit::Color;

constexpr float kCornersPerRadius = 3;

std::uint8_t mixed(std::uint8_t from, std::uint8_t to, float share) {
    return static_cast<std::uint8_t>(
        std::lround(std::lerp(static_cast<float>(from), static_cast<float>(to), share)));
}

Color halfway(const Color& a, const Color& b) {
    Color out{};
    for (std::size_t channel = 0; channel < out.size(); ++channel) {
        out[channel] = static_cast<std::uint8_t>((a[channel] + b[channel] + 1) / 2);
    }
    return out;
}

std::uint8_t partOf(std::size_t channel) {
    return channel == kAlphaChannel ? kPaintsAlpha : kPaintsColor;
}

}  // namespace

PaintSheet::PaintSheet(const PaintSource& source)
    : mark_(source.shape),
      room_(source.roomForSplits),
      shape_(source),
      groups_(source.groups),
      originals_(source.colors.size()) {
    for (const Color& color : source.colors) {
        corners_.push_back({color, color, color});
    }
}

void PaintSheet::load(const ModelPaint& paint) {
    checkFits(paint, mark_);
    for (std::size_t at = 0; at < paint.splits.size();) {
        const std::uint32_t edge = paint.splits[at];
        if (edge >= corners_.size()) {
            stagekit::fail("the paint is damaged, it splits a triangle that is not there");
        }
        split(edge);
        if (splits_.size() == at || splits_.size() > paint.splits.size() ||
            !std::equal(splits_.begin(), splits_.end(), paint.splits.begin())) {
            stagekit::fail("the paint is damaged, its added corners do not fit together");
        }
        at = splits_.size();
    }
    for (const auto& [corner, parts, color] : paint.corners) {
        if (corner >= corners_.size()) {
            stagekit::fail("the paint is damaged, it colors a corner that is not there");
        }
        for (std::size_t channel = 0; channel < color.size(); ++channel) {
            if ((parts & partOf(channel)) != 0) {
                corners_[corner].color[channel] = color[channel];
            }
        }
    }
}

void PaintSheet::split(std::uint32_t edge) {
    for (const std::uint32_t done : shape_.split(edge)) {
        const std::uint32_t from = done % kTriangleCorners;
        const std::uint32_t first = done - from;
        const std::uint32_t to = first + (from + 1) % kTriangleCorners;
        const Corner& a = corners_[done];
        const Corner& b = corners_[to];
        const Corner middle{halfway(a.original, b.original), halfway(a.color, b.color),
                            halfway(a.before, b.before), (a.cover + b.cover) / 2};
        for (std::uint32_t corner = 0; corner < kTriangleCorners; ++corner) {
            const Corner kept = corner == from ? middle : corners_[first + corner];
            corners_.push_back(kept);
        }
        corners_[to] = middle;
        splits_.push_back(done);
    }
}

void PaintSheet::begin(const PaintBrush& brush, const PaintHit& at) {
    brush_ = brush;
    startGroup_ = shape_.group(at.triangle);
    for (Corner& corner : corners_) {
        corner.before = corner.color;
        corner.cover = 0;
    }
    dab(at);
}

bool PaintSheet::reaches(std::uint32_t triangle, const PaintHit& at) const {
    const std::uint32_t group = shape_.group(triangle);
    return (!brush_.staysOnMaterial || group == startGroup_) &&
           (groups_[group].takes & brush_.parts) != 0 && shape_.faces(triangle, at.normal);
}

void PaintSheet::addCorners(const PaintHit& at) {
    const float wanted = brush_.radius / kCornersPerRadius;
    std::deque<std::uint32_t> open;
    for (std::uint32_t triangle = 0; triangle < shape_.size(); ++triangle) {
        if (reaches(triangle, at) && shape_.distance(triangle, at.point) < brush_.radius) {
            open.push_back(triangle);
        }
    }
    while (!open.empty() && !isFull()) {
        const std::uint32_t triangle = open.front();
        open.pop_front();
        const std::optional<std::uint32_t> edge = shape_.edgeToSplit(triangle, wanted);
        if (!edge || shape_.distance(triangle, at.point) >= brush_.radius) {
            continue;
        }
        const std::uint32_t before = shape_.size();
        split(*edge);
        open.push_back(triangle);
        for (std::uint32_t added = before; added < shape_.size(); ++added) {
            open.push_back(added);
        }
    }
}

float PaintSheet::coverAt(float distance) const {
    const float share = distance / brush_.radius;
    const float hard = 1 - brush_.softness;
    if (share >= 1) {
        return 0;
    }
    if (share <= hard) {
        return brush_.strength;
    }
    const float left = (1 - share) / brush_.softness;
    return brush_.strength * left * left * (3 - 2 * left);
}

void PaintSheet::cover(std::uint32_t index, float amount, std::uint8_t parts) {
    Corner& corner = corners_[index];
    corner.cover = std::max(corner.cover, amount);
    if (corner.cover == 0) {
        return;
    }
    const Color& target = brush_.action == PaintAction::Erase ? corner.original : brush_.color;
    for (std::size_t channel = 0; channel < target.size(); ++channel) {
        if ((parts & partOf(channel)) != 0) {
            corner.color[channel] = mixed(corner.before[channel], target[channel], corner.cover);
        }
    }
}

void PaintSheet::dab(const PaintHit& at) {
    if (brush_.addsCorners && brush_.action == PaintAction::Paint) {
        addCorners(at);
    }
    for (std::uint32_t triangle = 0; triangle < shape_.size(); ++triangle) {
        if (!reaches(triangle, at)) {
            continue;
        }
        const std::uint8_t parts = brush_.parts & groups_[shape_.group(triangle)].takes;
        const std::uint32_t first = triangle * kTriangleCorners;
        for (std::uint32_t corner = first; corner < first + kTriangleCorners; ++corner) {
            const float amount = coverAt(stagekit::length(shape_.point(corner) - at.point));
            if (amount > 0) {
                cover(corner, amount, parts);
            }
        }
    }
}

void PaintSheet::fill(const PaintBrush& brush, std::uint32_t group) {
    const std::uint8_t parts = brush.parts & groups_.at(group).takes;
    for (std::uint32_t index = 0; index < corners_.size(); ++index) {
        if (shape_.group(index / kTriangleCorners) != group) {
            continue;
        }
        for (std::size_t channel = 0; channel < brush.color.size(); ++channel) {
            if ((parts & partOf(channel)) != 0) {
                corners_[index].color[channel] = brush.color[channel];
            }
        }
    }
}

void PaintSheet::clear() {
    for (Corner& corner : corners_) {
        corner.color = corner.original;
    }
}

Color PaintSheet::colorAt(const PaintHit& at) const {
    const std::array<float, 3> shares = shape_.shares(at.triangle, at.point);
    Color out{};
    for (std::size_t channel = 0; channel < out.size(); ++channel) {
        float sum = 0;
        for (std::uint32_t corner = 0; corner < kTriangleCorners; ++corner) {
            const Color& color = corners_[at.triangle * kTriangleCorners + corner].color;
            sum += static_cast<float>(color[channel]) * shares[corner];
        }
        out[channel] = static_cast<std::uint8_t>(std::lround(std::clamp(sum, 0.0F, 255.0F)));
    }
    return out;
}

std::uint8_t PaintSheet::partsOf(const Corner& corner) const {
    std::uint8_t out = 0;
    for (std::size_t channel = 0; channel < corner.color.size(); ++channel) {
        if (corner.color[channel] != corner.original[channel]) {
            out |= partOf(channel);
        }
    }
    return out;
}

bool PaintSheet::isPainted(std::uint32_t group) const {
    for (std::uint32_t index = 0; index < corners_.size(); ++index) {
        if (shape_.group(index / kTriangleCorners) == group && partsOf(corners_[index]) != 0) {
            return true;
        }
    }
    return false;
}

ModelPaint PaintSheet::paint() const {
    ModelPaint out{.shape = mark_};
    for (std::uint32_t index = 0; index < corners_.size(); ++index) {
        if (const std::uint8_t parts = partsOf(corners_[index]); parts != 0) {
            out.corners.push_back({index, parts, corners_[index].color});
        }
    }
    if (!out.corners.empty()) {
        out.splits = splits_;
    }
    return out;
}

}  // namespace stageforge
