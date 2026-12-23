#include "scene/plant_cache.hpp"

namespace stageforge {
namespace {

constexpr float kClumpRadius = 25;
constexpr float kClumpHeight = 90;

}  // namespace

void PlantCache::setGround(unsigned room, const std::vector<stagekit::Triangle>& triangles) {
    grounds_.insert_or_assign(room, GroundMap(triangles));
    groups_.clear();
}

const PlantGroup& PlantCache::get(const Object& object, unsigned room) {
    PlantGroup& group = groups_[object.id];
    if (group.object == object) {
        return group;
    }
    group = {object, makeClumps(object), {}};
    const auto ground = grounds_.find(room);
    for (Clump& clump : group.clumps) {
        if (ground != grounds_.end()) {
            clump.position.y = ground->second.below(clump.position).value_or(clump.position.y);
        }
        group.bounds.add(clump.position - stagekit::Vec3{kClumpRadius, 0, kClumpRadius});
        group.bounds.add(clump.position + stagekit::Vec3{kClumpRadius, kClumpHeight, kClumpRadius});
    }
    return group;
}

}  // namespace stageforge
