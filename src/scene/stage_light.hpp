#pragma once

#include <string>

#include "scene/scene.hpp"
#include "stagekit/stage/daylight.hpp"

namespace stageforge {

struct StageLight {
    stagekit::Daylight day;
    std::string sky;
    bool operator==(const StageLight&) const = default;
};

[[nodiscard]] Object newLight(StageLight light);
[[nodiscard]] const Object* findLight(const Scene& scene);

}  // namespace stageforge
