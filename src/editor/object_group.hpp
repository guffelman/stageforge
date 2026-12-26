#pragma once

#include <filesystem>
#include <vector>

#include "scene/scene.hpp"

namespace stageforge {

struct ObjectGroup {
    std::filesystem::path folder;
    std::vector<Object> objects;
};

void moveInto(ObjectGroup& group, const std::filesystem::path& folder);

}  // namespace stageforge
