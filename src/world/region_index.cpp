#include "world/region_index.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <tuple>
#include <utility>

#include "utility/hash.hpp"

namespace stageforge {
namespace {

using stagekit::Bounds;
using stagekit::Vec3;

constexpr std::uint32_t kLeaf = 8;
constexpr RegionId kNone = std::numeric_limits<RegionId>::max();

bool isWhole(const Bounds& box) {
    const Vec3 sum = box.low + box.high;
    return !box.empty() && std::isfinite(sum.x + sum.y + sum.z);
}

bool holds(const Bounds& box, const Vec3& widest, const RegionReach& reach) {
    const float more = std::fmax(reach.sight - 1, 0.0F);
    const Vec3 grow = widest * more + Vec3{1, 1, 1} * reach.ahead;
    const auto& [x, y, z] = reach.eye;
    return x >= box.low.x - grow.x && x <= box.high.x + grow.x && y >= box.low.y - grow.y &&
           y <= box.high.y + grow.y && z >= box.low.z - grow.z && z <= box.high.z + grow.z;
}

bool isSeen(const Bounds& box, const RegionReach& reach) {
    const Vec3 half = box.size() * (0.5F * reach.sight);
    const Vec3 away = reach.eye - box.center();
    return std::fabs(away.x) <= half.x + reach.ahead && std::fabs(away.y) <= half.y + reach.ahead &&
           std::fabs(away.z) <= half.z + reach.ahead;
}

bool meets(const Bounds& a, const Bounds& b) {
    return a.low.x <= b.high.x && a.high.x >= b.low.x && a.low.z <= b.high.z && a.high.z >= b.low.z;
}

Vec3 wider(const Vec3& a, const Vec3& b) {
    return {std::fmax(a.x, b.x), std::fmax(a.y, b.y), std::fmax(a.z, b.z)};
}

}  // namespace

RegionIndex::RegionIndex(std::vector<stagekit::WorldRegion> regions)
    : regions_(std::move(regions)) {
    broken_ = std::erase_if(regions_, [](const stagekit::WorldRegion& region) {
        return region.id.empty() || !isWhole(region.seenFrom);
    });
    ids_.reserve(regions_.size());
    std::set<std::string_view> conditions;
    Hash version;
    for (RegionId region = 0; region < regions_.size(); ++region) {
        const stagekit::WorldRegion& info = regions_[region];
        broken_ += ids_.emplace(info.id, region).second ? 0 : 1;
        bounds_.add(info.seenFrom.center());
        objects_ += info.objects;
        version.add(info.id).add(info.objects);
        if (!info.condition.empty()) {
            conditions.insert(info.condition);
        }
    }
    version_ = version.value();
    conditions_.assign(conditions.begin(), conditions.end());
    linkParents();
    order_.resize(regions_.size());
    std::iota(order_.begin(), order_.end(), 0);
    if (!order_.empty()) {
        nodes_.reserve(order_.size() / kLeaf * 4 + 1);
        split(0, static_cast<std::uint32_t>(order_.size()));
    }
}

void RegionIndex::linkParents() {
    parents_.assign(regions_.size(), kNone);
    depths_.assign(regions_.size(), 0);
    for (RegionId region = 0; region < regions_.size(); ++region) {
        if (const std::string& parent = regions_[region].parent; !parent.empty()) {
            parents_[region] = find(parent).value_or(kNone);
        }
    }
    std::vector<bool> known(regions_.size());
    std::vector<RegionId> chain;
    for (RegionId region = 0; region < regions_.size(); ++region) {
        chain.clear();
        RegionId at = region;
        while (at != kNone && !known[at]) {
            if (std::ranges::find(chain, at) != chain.end()) {
                parents_[chain.back()] = kNone;
                ++broken_;
                break;
            }
            chain.push_back(at);
            at = parents_[at];
        }
        for (; !chain.empty(); chain.pop_back()) {
            const RegionId next = chain.back();
            depths_[next] = parents_[next] == kNone ? 0 : depths_[parents_[next]] + 1;
            known[next] = true;
        }
    }
}

void RegionIndex::split(std::uint32_t first, std::uint32_t count) {
    const std::size_t at = nodes_.size();
    nodes_.push_back({.first = first, .count = count});
    Bounds middles;
    for (std::uint32_t index = first; index < first + count; ++index) {
        const Bounds& box = regions_[order_[index]].seenFrom;
        nodes_[at].box.merge(box);
        nodes_[at].widest = wider(nodes_[at].widest, box.size() * 0.5F);
        middles.add(box.center());
    }
    if (count <= kLeaf) {
        return;
    }
    const Vec3 size = middles.size();
    const float Vec3::* axis = size.x >= size.z ? &Vec3::x : &Vec3::z;
    if (size.y > size.*axis) {
        axis = &Vec3::y;
    }
    const auto begin = order_.begin() + first;
    std::nth_element(begin, begin + count / 2, begin + count, [&](RegionId a, RegionId b) {
        return regions_[a].seenFrom.center().*axis < regions_[b].seenFrom.center().*axis;
    });
    nodes_[at].count = 0;
    split(first, count / 2);
    nodes_[at].right = static_cast<std::uint32_t>(nodes_.size());
    split(first + count / 2, count - count / 2);
}

template <typename Accepts, typename Take>
void RegionIndex::visit(const Accepts& accepts, const Take& take) const {
    std::vector<std::uint32_t> open;
    if (!nodes_.empty()) {
        open.push_back(0);
    }
    while (!open.empty()) {
        const std::uint32_t at = open.back();
        open.pop_back();
        const Node& node = nodes_[at];
        if (!accepts(node)) {
            continue;
        }
        if (node.right != 0) {
            open.push_back(node.right);
            open.push_back(at + 1);
            continue;
        }
        for (std::uint32_t index = node.first; index < node.first + node.count; ++index) {
            take(order_[index]);
        }
    }
}

std::vector<RegionId> RegionIndex::around(const RegionReach& reach,
                                          const std::set<std::string>& conditions) const {
    std::vector<RegionId> found;
    const auto isOn = [&](RegionId region) {
        const std::string& condition = regions_[region].condition;
        return condition.empty() || conditions.contains(condition);
    };
    visit([&](const Node& node) { return holds(node.box, node.widest, reach); },
          [&](RegionId region) {
              if (isSeen(regions_[region].seenFrom, reach) && isOn(region)) {
                  found.push_back(region);
              }
          });
    std::set<RegionId> parents;
    for (const RegionId region : found) {
        for (RegionId up = parents_[region]; up != kNone && parents.insert(up).second;) {
            up = parents_[up];
        }
    }
    found.insert(found.end(), parents.begin(), parents.end());
    std::vector<std::tuple<unsigned, float, RegionId>> order;
    order.reserve(found.size());
    for (const RegionId region : found) {
        order.emplace_back(depths_[region],
                           stagekit::length(regions_[region].seenFrom.center() - reach.eye),
                           region);
    }
    std::ranges::sort(order);
    found.clear();
    for (const auto& [depth, distance, region] : order) {
        if (found.empty() || found.back() != region) {
            found.push_back(region);
        }
    }
    return found;
}

bool RegionIndex::sees(RegionId region, const RegionReach& reach) const {
    return isSeen(regions_[region].seenFrom, reach);
}

bool RegionIndex::touch(RegionId a, RegionId b) const {
    return meets(regions_[a].seenFrom, regions_[b].seenFrom);
}

std::vector<RegionId> RegionIndex::inside(const Bounds& box) const {
    std::vector<RegionId> out;
    visit([&](const Node& node) { return meets(node.box, box); },
          [&](RegionId region) {
              const Vec3 middle = regions_[region].seenFrom.center();
              if (meets({middle, middle}, box)) {
                  out.push_back(region);
              }
          });
    return out;
}

std::vector<RegionId> RegionIndex::over(float x, float z) const {
    const auto isOver = [&](const Bounds& box) {
        return x >= box.low.x && x <= box.high.x && z >= box.low.z && z <= box.high.z;
    };
    std::vector<RegionId> out;
    visit([&](const Node& node) { return isOver(node.box); },
          [&](RegionId region) {
              if (isOver(regions_[region].seenFrom)) {
                  out.push_back(region);
              }
          });
    return out;
}

std::optional<RegionId> RegionIndex::find(std::string_view id) const {
    const auto found = ids_.find(id);
    return found != ids_.end() ? std::optional(found->second) : std::nullopt;
}

std::optional<RegionId> RegionIndex::parent(RegionId region) const {
    return parents_[region] == kNone ? std::nullopt : std::optional(parents_[region]);
}

}  // namespace stageforge
