#pragma once

#include <compare>
#include <cstdint>
#include <limits>
#include <set>
#include <vector>

#include "stagekit/utility/math.hpp"
#include "world/model_table.hpp"
#include "world/region_index.hpp"

namespace stageforge {

struct StockRef {
    RegionId region = 0;
    std::uint32_t index = 0;
    auto operator<=>(const StockRef&) const = default;
};

using FamilyId = std::uint32_t;
inline constexpr FamilyId kNoFamily = std::numeric_limits<FamilyId>::max();

[[nodiscard]] float sizesAway(const stagekit::Vec3& middle, float radius,
                              const stagekit::Vec3& eye);

class StandIns {
public:
    struct Child {
        RegionId region = 0;
        ModelId model = 0;
        float farthest = 0;
        stagekit::Vec3 middle;
        float radius = 0;
    };

    void clear();
    [[nodiscard]] FamilyId add(const StockRef& head, const stagekit::Vec3& middle, float given,
                               FamilyId outer);
    void nest(FamilyId family, FamilyId outer) { families_[family].outer = outer; }
    void join(FamilyId family, const Child& child);
    [[nodiscard]] bool leave(FamilyId family, RegionId region);
    void dissolve(FamilyId family);
    void look(const stagekit::Vec3& eye, float sight, float finest) {
        eye_ = eye;
        sight_ = sight;
        finest_ = finest;
        ++now_;
    }
    [[nodiscard]] bool opens(FamilyId family, const ModelTable& models);
    [[nodiscard]] float opensFrom(FamilyId family) const {
        return families_[family].farthest * sight_;
    }
    [[nodiscard]] float farthest(FamilyId family, float own) const {
        return isGiven(family) ? families_[family].given : own;
    }
    [[nodiscard]] bool isGiven(FamilyId family) const { return families_[family].given > 0; }
    [[nodiscard]] std::set<RegionId> regions(FamilyId family) const;
    [[nodiscard]] const StockRef& head(FamilyId family) const { return families_[family].head; }
    [[nodiscard]] const stagekit::Vec3& middle(FamilyId family) const {
        return families_[family].middle;
    }

private:
    [[nodiscard]] bool matters(const Child& child, float distance) const;

    struct Family {
        StockRef head;
        stagekit::Vec3 middle;
        float given = 0;
        FamilyId outer = kNoFamily;
        std::vector<Child> children;
        float farthest = 0;
        std::uint64_t seen = 0;
        std::uint64_t checked = 0;
        bool ready = false;
        bool open = false;
    };

    std::vector<Family> families_;
    std::vector<FamilyId> free_;
    stagekit::Vec3 eye_;
    float sight_ = 1;
    float finest_ = 0;
    std::uint64_t now_ = 0;
};

}  // namespace stageforge
