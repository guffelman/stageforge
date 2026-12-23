#include "scene/stage_light.hpp"

#include <algorithm>
#include <memory>
#include <utility>

namespace stageforge {

Object newLight(StageLight light) {
    Object out;
    out.tag = kLightList;
    out.name = "Light and sky";
    out.light = std::make_shared<const StageLight>(std::move(light));
    return out;
}

const Object* findLight(const Scene& scene) {
    const auto found = std::ranges::find_if(
        scene.objects(), [](const auto& entry) { return entry.second.isLight(); });
    return found != scene.objects().end() ? &found->second : nullptr;
}

}  // namespace stageforge
