#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "stagekit/plugin/worlds.hpp"

namespace stageforge {

using RegionId = std::uint32_t;

struct RegionReach {
    stagekit::Vec3 eye;
    float sight = 1;
    float ahead = 0;
};

class RegionIndex {
public:
    RegionIndex() = default;
    explicit RegionIndex(std::vector<stagekit::WorldRegion> regions);
    RegionIndex(RegionIndex&&) = default;
    RegionIndex& operator=(RegionIndex&&) = default;
    RegionIndex(const RegionIndex&) = delete;
    RegionIndex& operator=(const RegionIndex&) = delete;
    ~RegionIndex() = default;

    [[nodiscard]] std::vector<RegionId> around(const RegionReach& reach,
                                               const std::set<std::string>& conditions) const;
    [[nodiscard]] std::vector<RegionId> inside(const stagekit::Bounds& box) const;
    [[nodiscard]] std::vector<RegionId> over(float x, float z) const;
    [[nodiscard]] bool sees(RegionId region, const RegionReach& reach) const;
    [[nodiscard]] bool touch(RegionId a, RegionId b) const;
    [[nodiscard]] std::optional<RegionId> find(std::string_view id) const;
    [[nodiscard]] std::optional<RegionId> parent(RegionId region) const;
    [[nodiscard]] unsigned depth(RegionId region) const { return depths_[region]; }
    [[nodiscard]] const stagekit::WorldRegion& at(RegionId region) const {
        return regions_[region];
    }
    [[nodiscard]] std::size_t size() const { return regions_.size(); }
    [[nodiscard]] std::size_t objects() const { return objects_; }
    [[nodiscard]] const stagekit::Bounds& bounds() const { return bounds_; }
    [[nodiscard]] const std::vector<std::string>& conditions() const { return conditions_; }
    [[nodiscard]] std::size_t broken() const { return broken_; }
    [[nodiscard]] std::uint64_t version() const { return version_; }

private:
    struct Node {
        stagekit::Bounds box;
        stagekit::Vec3 widest;
        std::uint32_t first = 0;
        std::uint32_t count = 0;
        std::uint32_t right = 0;
    };

    void linkParents();
    void split(std::uint32_t first, std::uint32_t count);
    template <typename Accepts, typename Take>
    void visit(const Accepts& accepts, const Take& take) const;

    std::vector<stagekit::WorldRegion> regions_;
    std::unordered_map<std::string_view, RegionId> ids_;
    std::vector<RegionId> parents_;
    std::vector<unsigned> depths_;
    std::vector<RegionId> order_;
    std::vector<Node> nodes_;
    std::vector<std::string> conditions_;
    stagekit::Bounds bounds_;
    std::size_t objects_ = 0;
    std::size_t broken_ = 0;
    std::uint64_t version_ = 0;
};

}  // namespace stageforge
