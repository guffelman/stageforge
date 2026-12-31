#include "world/stand_ins.hpp"

#include <algorithm>
#include <cmath>

namespace stageforge {

float sizesAway(const stagekit::Vec3& middle, float radius, const stagekit::Vec3& eye) {
    const float gap = std::fmax(stagekit::length(middle - eye) - radius, 0.0F);
    return gap / std::fmax(2 * radius, 1.0F);
}

void StandIns::clear() {
    families_.clear();
    free_.clear();
}

FamilyId StandIns::add(const StockRef& head, const stagekit::Vec3& middle, float given,
                       FamilyId outer) {
    FamilyId out = static_cast<FamilyId>(families_.size());
    if (free_.empty()) {
        families_.emplace_back();
    } else {
        out = free_.back();
        free_.pop_back();
    }
    families_[out] = {.head = head, .middle = middle, .given = given, .outer = outer};
    return out;
}

void StandIns::join(FamilyId family, const Child& child) {
    Family& at = families_[family];
    at.children.push_back(child);
    at.children.back().farthest = farthest(family, child.farthest);
    at.farthest = std::fmax(at.farthest, at.children.back().farthest);
    at.ready = false;
}

bool StandIns::leave(FamilyId family, RegionId region) {
    Family& at = families_[family];
    std::erase_if(at.children, [&](const Child& child) { return child.region == region; });
    if (at.children.empty()) {
        free_.push_back(family);
        return true;
    }
    at.farthest = std::ranges::max_element(at.children, {}, &Child::farthest)->farthest;
    return false;
}

void StandIns::dissolve(FamilyId family) {
    families_[family].children.clear();
    free_.push_back(family);
}

std::set<RegionId> StandIns::regions(FamilyId family) const {
    std::set<RegionId> out;
    for (const Child& child : families_[family].children) {
        out.insert(child.region);
    }
    return out;
}

bool StandIns::matters(const Child& child, float distance) const {
    return child.farthest * sight_ >= distance &&
           sizesAway(child.middle, child.radius, eye_) * finest_ <= 1;
}

bool StandIns::opens(FamilyId family, const ModelTable& models) {
    Family& at = families_[family];
    if (at.seen == now_) {
        return at.open;
    }
    at.seen = now_;
    const float distance = stagekit::length(at.middle - eye_);
    const bool isNear = distance <= opensFrom(family);
    if (!isNear) {
        at.ready = false;
    } else if (!at.ready || at.checked != models.revision()) {
        at.checked = models.revision();
        at.ready = std::ranges::all_of(at.children, [&](const Child& child) {
            return !matters(child, distance) || models.at(child.model).settled();
        });
    }
    at.open = isNear && at.ready;
    if (at.outer != kNoFamily && !opens(at.outer, models)) {
        families_[family].open = false;
    }
    return families_[family].open;
}

}  // namespace stageforge
