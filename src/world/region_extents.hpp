#pragma once

#include <mutex>
#include <optional>
#include <unordered_map>

#include "world/region_index.hpp"

namespace stageforge {

class RegionExtents {
public:
    void set(RegionId region, const stagekit::Bounds& bounds) {
        const std::scoped_lock lock(mutex_);
        known_.insert_or_assign(region, bounds);
    }
    [[nodiscard]] std::optional<stagekit::Bounds> of(RegionId region) const {
        const std::scoped_lock lock(mutex_);
        const auto found = known_.find(region);
        return found != known_.end() ? std::optional(found->second) : std::nullopt;
    }

private:
    mutable std::mutex mutex_;
    std::unordered_map<RegionId, stagekit::Bounds> known_;
};

}  // namespace stageforge
