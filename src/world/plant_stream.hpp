#pragma once

#include <cstddef>
#include <map>
#include <set>
#include <vector>

#include "scene/plant_draw.hpp"
#include "world/model_table.hpp"
#include "world/region_index.hpp"

namespace stageforge {

class IWorldSource;

struct PlantSpot {
    RegionId region = 0;
    float distance = 0;
};

class PlantStream {
public:
    struct Patch {
        PlantPatch about;
        ModelId model = 0;
    };

    explicit PlantStream(IWorldSource& source) : source_(source) {}

    void clear();
    void choose(std::vector<PlantSpot> near, std::size_t limit);
    void receive(const PlantBlock& block, ModelTable& models);
    void need(ModelTable& models, const stagekit::Vec3& eye, float sight) const;

    [[nodiscard]] const std::map<RegionId, std::vector<Patch>>& held() const { return held_; }
    [[nodiscard]] std::size_t bytes() const;
    [[nodiscard]] std::size_t waiting() const { return wanted_.size() - held_.size(); }
    [[nodiscard]] bool isFull() const { return full_; }

private:
    IWorldSource& source_;
    std::set<RegionId> wanted_;
    std::map<RegionId, std::vector<Patch>> held_;
    std::map<RegionId, std::size_t> sizes_;
    bool full_ = false;
};

[[nodiscard]] float distanceTo(const stagekit::Bounds& box, const stagekit::Vec3& eye);

}  // namespace stageforge
