#pragma once

#include <string>
#include <vector>

#include "assets/model_name.hpp"
#include "assets/picture_order.hpp"
#include "world/region_index.hpp"

namespace stageforge {

class IWorldSource {
public:
    virtual ~IWorldSource() = default;

    virtual void readRegions(std::vector<RegionId> nearestFirst) = 0;
    virtual void loadModels(std::vector<ModelName> nearestFirst) = 0;
    virtual void loadPictures(std::vector<PictureOrder> nearestFirst) = 0;
    virtual void dropModel(const std::string& model) = 0;
    virtual void readPlants(std::vector<RegionId> nearestFirst) = 0;
    virtual void dropPlants(RegionId region) = 0;
};

}  // namespace stageforge
