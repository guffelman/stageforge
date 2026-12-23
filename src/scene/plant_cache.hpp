#pragma once

#include <map>
#include <optional>

#include "scene/ground_map.hpp"
#include "scene/plants.hpp"

namespace stageforge {

struct PlantGroup {
    Object object;
    std::vector<Clump> clumps;
    stagekit::Bounds bounds;
};

class PlantCache {
public:
    void setGround(unsigned room, const std::vector<stagekit::Triangle>& triangles);
    const PlantGroup& get(const Object& object, unsigned room);

private:
    std::map<unsigned, GroundMap> grounds_;
    std::map<ObjectId, PlantGroup> groups_;
};

}  // namespace stageforge
