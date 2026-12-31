#include "scene/paint_shape.hpp"

#include <algorithm>
#include <cmath>
#include <tuple>

#include "scene/hit.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

Vec3 nearestOnEdge(const Vec3& from, const Vec3& to, const Vec3& point) {
    const Vec3 along = to - from;
    const float size = stagekit::dot(along, along);
    const float share = size > 0 ? stagekit::dot(point - from, along) / size : 0;
    return from + along * std::clamp(share, 0.0F, 1.0F);
}

}  // namespace

PaintShape::PaintShape(const PaintSource& source)
    : matrices_(source.matrixOf), groups_(source.groupOf) {
    std::map<std::tuple<float, float, float>, std::uint32_t> known;
    for (const Vec3& point : source.points) {
        const auto [found, isNew] = known.try_emplace({point.x, point.y, point.z},
                                                      static_cast<std::uint32_t>(points_.size()));
        if (isNew) {
            points_.push_back(point);
        }
        welded_.push_back(found->second);
    }
    matrices_.resize(welded_.size());
    for (std::uint32_t triangle = 0; triangle < groups_.size(); ++triangle) {
        sides_.push_back(source.groups.at(groups_[triangle]).side);
        link(triangle);
    }
}

PaintShape::Edge PaintShape::edgeOf(std::uint32_t triangle, std::uint32_t from) const {
    const std::uint32_t first = triangle * kTriangleCorners;
    return std::minmax(welded_[first + from], welded_[first + (from + 1) % kTriangleCorners]);
}

std::uint32_t PaintShape::cornerFrom(std::uint32_t triangle, const Edge& edge) const {
    std::uint32_t from = 0;
    while (edgeOf(triangle, from) != edge) {
        ++from;
    }
    return from;
}

bool PaintShape::isFlat(std::uint32_t triangle) const {
    const std::uint32_t first = triangle * kTriangleCorners;
    return welded_[first] == welded_[first + 1] || welded_[first + 1] == welded_[first + 2] ||
           welded_[first + 2] == welded_[first];
}

std::vector<std::uint32_t> PaintShape::sharing(const Edge& edge) const {
    const auto found = edges_.find(edge);
    return found == edges_.end() ? std::vector<std::uint32_t>{} : found->second;
}

bool PaintShape::canSplit(const Edge& edge) const {
    const std::vector<std::uint32_t> triangles = sharing(edge);
    return !triangles.empty() && std::ranges::all_of(triangles, [&](std::uint32_t triangle) {
        const std::uint32_t first = triangle * kTriangleCorners;
        const std::uint32_t from = cornerFrom(triangle, edge);
        return matrices_[first + from] == matrices_[first + (from + 1) % kTriangleCorners];
    });
}

void PaintShape::link(std::uint32_t triangle) {
    if (isFlat(triangle)) {
        return;
    }
    for (std::uint32_t from = 0; from < kTriangleCorners; ++from) {
        edges_[edgeOf(triangle, from)].push_back(triangle);
    }
}

void PaintShape::unlink(std::uint32_t triangle) {
    for (std::uint32_t from = 0; from < kTriangleCorners; ++from) {
        std::erase(edges_[edgeOf(triangle, from)], triangle);
    }
}

std::vector<std::uint32_t> PaintShape::split(std::uint32_t edge) {
    const Edge wanted = edgeOf(edge / kTriangleCorners, edge % kTriangleCorners);
    if (!canSplit(wanted)) {
        return {};
    }
    const auto middle = static_cast<std::uint32_t>(points_.size());
    points_.push_back((points_[wanted.first] + points_[wanted.second]) * 0.5F);
    std::vector<std::uint32_t> out;
    for (const std::uint32_t triangle : sharing(wanted)) {
        const std::uint32_t from = cornerFrom(triangle, wanted);
        unlink(triangle);
        const std::uint32_t first = triangle * kTriangleCorners;
        const std::uint32_t added = size();
        for (std::uint32_t corner = 0; corner < kTriangleCorners; ++corner) {
            welded_.push_back(corner == from ? middle : welded_[first + corner]);
            matrices_.push_back(matrices_[first + corner]);
        }
        welded_[first + (from + 1) % kTriangleCorners] = middle;
        groups_.push_back(groups_[triangle]);
        sides_.push_back(sides_[triangle]);
        link(triangle);
        link(added);
        out.push_back(first + from);
    }
    return out;
}

std::array<Vec3, 3> PaintShape::corners(std::uint32_t triangle) const {
    const std::uint32_t first = triangle * kTriangleCorners;
    return {point(first), point(first + 1), point(first + 2)};
}

Vec3 PaintShape::normal(std::uint32_t triangle) const {
    const auto [a, b, c] = corners(triangle);
    const Vec3 out = stagekit::cross(b - a, c - a);
    return sides_[triangle] == SeenSide::Clockwise ? out * -1.0F : out;
}

bool PaintShape::faces(std::uint32_t triangle, const Vec3& way) const {
    return sides_[triangle] == SeenSide::Both || stagekit::dot(normal(triangle), way) > 0;
}

float PaintShape::distance(std::uint32_t triangle, const Vec3& from) const {
    const auto [a, b, c] = corners(triangle);
    const Vec3 up = stagekit::cross(b - a, c - a);
    const float size = stagekit::dot(up, up);
    if (size > 0) {
        const auto isInside = [&](const Vec3& start, const Vec3& end) {
            return stagekit::dot(stagekit::cross(end - start, from - start), up) >= 0;
        };
        if (isInside(a, b) && isInside(b, c) && isInside(c, a)) {
            return std::abs(stagekit::dot(from - a, up)) / std::sqrt(size);
        }
    }
    return std::min({stagekit::length(nearestOnEdge(a, b, from) - from),
                     stagekit::length(nearestOnEdge(b, c, from) - from),
                     stagekit::length(nearestOnEdge(c, a, from) - from)});
}

std::optional<std::uint32_t> PaintShape::edgeToSplit(std::uint32_t triangle, float longest) const {
    if (isFlat(triangle)) {
        return std::nullopt;
    }
    const std::array<Vec3, 3> points = corners(triangle);
    std::optional<std::uint32_t> out;
    for (std::uint32_t from = 0; from < kTriangleCorners; ++from) {
        const float size = stagekit::length(points[(from + 1) % kTriangleCorners] - points[from]);
        if (size > longest && canSplit(edgeOf(triangle, from))) {
            out = triangle * kTriangleCorners + from;
            longest = size;
        }
    }
    return out;
}

std::optional<PaintHit> PaintShape::hit(const Ray& ray) const {
    Nearest<std::uint32_t> nearest;
    for (std::uint32_t triangle = 0; triangle < size(); ++triangle) {
        if (const auto distance = hitTriangle(ray, corners(triangle));
            distance && *distance < nearest.distance && faces(triangle, ray.direction * -1.0F)) {
            nearest.offer(distance, triangle);
        }
    }
    if (!nearest.value) {
        return std::nullopt;
    }
    Vec3 up = stagekit::normalized(normal(*nearest.value));
    if (stagekit::dot(up, ray.direction) > 0) {
        up = up * -1.0F;
    }
    return PaintHit{*nearest.value, ray.at(nearest.distance), up};
}

std::array<float, 3> PaintShape::shares(std::uint32_t triangle, const Vec3& at) const {
    const auto [a, b, c] = corners(triangle);
    const Vec3 up = stagekit::cross(b - a, c - a);
    const float size = stagekit::dot(up, up);
    if (size == 0) {
        return {1, 0, 0};
    }
    const float first = stagekit::dot(stagekit::cross(c - b, at - b), up) / size;
    const float second = stagekit::dot(stagekit::cross(a - c, at - c), up) / size;
    return {first, second, 1 - first - second};
}

}  // namespace stageforge
