#include "world/area_book.hpp"

#include <algorithm>
#include <cmath>
#include <span>
#include <tuple>
#include <utility>

namespace stageforge {
namespace {

using stagekit::Vec3;

bool isInside(std::span<const Vec3> outline, float x, float z) {
    bool inside = false;
    for (std::size_t at = 0, before = outline.size() - 1; at < outline.size(); before = at++) {
        const Vec3& a = outline[at];
        const Vec3& b = outline[before];
        if ((a.z > z) != (b.z > z) && x < (b.x - a.x) * (z - a.z) / (b.z - a.z) + a.x) {
            inside = !inside;
        }
    }
    return inside;
}

bool contains(const AreaBook::Area& area, float x, float z) {
    const MapBox& box = area.box;
    return x >= box.west && x <= box.east && z >= box.north && z <= box.south &&
           std::ranges::any_of(area.about.outlines,
                               [&](const auto& outline) { return isInside(outline, x, z); });
}

MapBox boxOf(const stagekit::WorldArea& area) {
    MapBox box{area.position.x, area.position.z, area.position.x, area.position.z};
    bool isFirst = true;
    for (const auto& outline : area.outlines) {
        for (const Vec3& point : outline) {
            if (std::exchange(isFirst, false)) {
                box = {point.x, point.z, point.x, point.z};
            }
            box = {std::fmin(box.west, point.x), std::fmin(box.north, point.z),
                   std::fmax(box.east, point.x), std::fmax(box.south, point.z)};
        }
    }
    return box;
}

}  // namespace

AreaBook::AreaBook(std::vector<stagekit::AreaLevel> levels, std::vector<stagekit::WorldArea> areas)
    : levels_(std::move(levels)) {
    areas_.reserve(areas.size());
    for (stagekit::WorldArea& about : areas) {
        std::erase_if(about.outlines, [](const auto& outline) { return outline.size() < 3; });
        const auto level = std::ranges::find(levels_, about.level, &stagekit::AreaLevel::id);
        const MapBox box = boxOf(about);
        text_.add(about.title);
        ids_.try_emplace(about.id, static_cast<AreaId>(areas_.size()));
        areas_.push_back({.about = std::move(about),
                          .level = static_cast<std::size_t>(level - levels_.begin()),
                          .parent = std::nullopt,
                          .below = {},
                          .box = box,
                          .size = box.side()});
    }
    text_.finish();
    linkParents();
}

bool AreaBook::isAbove(AreaId area, AreaId other) const {
    for (std::optional<AreaId> at = other; at; at = areas_[*at].parent) {
        if (*at == area) {
            return true;
        }
    }
    return false;
}

void AreaBook::linkParents() {
    for (AreaId at = 0; at < areas_.size(); ++at) {
        Area& area = areas_[at];
        const auto parent = find(area.about.parent);
        if (parent && !isAbove(at, *parent)) {
            area.parent = parent;
        }
    }
    for (AreaId at = 0; at < areas_.size(); ++at) {
        const auto& parent = areas_[at].parent;
        (parent ? areas_[*parent].below : top_).push_back(at);
    }
    const auto order = [&](AreaId area) {
        return std::tie(areas_[area].level, areas_[area].about.title);
    };
    std::ranges::sort(top_, {}, order);
    for (Area& area : areas_) {
        std::ranges::sort(area.below, {}, order);
    }
}

std::optional<AreaId> AreaBook::find(std::string_view id) const {
    const auto found = ids_.find(std::string(id));
    return found != ids_.end() ? std::optional(found->second) : std::nullopt;
}

std::optional<AreaId> AreaBook::around(float x, float z) const {
    std::optional<AreaId> out;
    for (AreaId at = 0; at < areas_.size(); ++at) {
        const Area& area = areas_[at];
        const bool isCloser = !out || area.level > areas_[*out].level ||
                              (area.level == areas_[*out].level && area.size < areas_[*out].size);
        if (isCloser && contains(area, x, z)) {
            out = at;
        }
    }
    return out;
}

std::optional<AreaId> AreaBook::of(std::string_view id, const Vec3& position) const {
    const auto known = find(id);
    return known ? known : around(position.x, position.z);
}

std::string AreaBook::pathOf(AreaId area) const {
    std::string out;
    for (std::optional<AreaId> at = area; at; at = areas_[*at].parent) {
        out += (out.empty() ? "" : ", ") + areas_[*at].about.title;
    }
    return out;
}

}  // namespace stageforge
