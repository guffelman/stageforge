#pragma once

#include <string>

#include "scene/scene.hpp"
#include "stagekit/framework/screen_look.hpp"
#include "stagekit/stage/baked_light.hpp"
#include "stagekit/stage/daylight.hpp"

namespace stageforge {

struct StageLight {
    stagekit::Daylight day;
    std::string sky;
    bool baked = false;
    std::string bakeQuality{stagekit::kUsualBake};
    stagekit::ScreenLook screen;
    std::string music;

    [[nodiscard]] stagekit::LiveLight live() const {
        return baked ? stagekit::liveLight(day) : stagekit::LiveLight{};
    }
    bool operator==(const StageLight&) const = default;
};

[[nodiscard]] Object newLight(StageLight light);
[[nodiscard]] Object newLamp();
[[nodiscard]] stagekit::Lamp lampOf(const Object& object);
[[nodiscard]] const Object* findLight(const Scene& scene);

}  // namespace stageforge
