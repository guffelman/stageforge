#pragma once

#include <optional>
#include <vector>

#include "scene/camera.hpp"
#include "scene/instance.hpp"
#include "scene/place_light.hpp"
#include "scene/plant_draw.hpp"
#include "world/layer_stream.hpp"
#include "world/world_painter.hpp"

namespace stageforge {

struct FrameParts {
    CameraView camera;
    std::vector<InstanceGroup> groups;
    std::vector<PlantDraw> plants;
    std::vector<Instance> markers;
    std::vector<Instance> ghosts;
    std::vector<Instance> handles;
    std::optional<PlaceLight> place;
    stagekit::Vec3 origin;
};

[[nodiscard]] stagekit::Vec3 renderOrigin(const stagekit::Vec3& eye);
inline constexpr float kPlayerReach = 100;

[[nodiscard]] Instance playerBox(const stagekit::Vec3& position);
void addLayers(LayerStream& layers, FrameParts& frame);
void addWorld(WorldPicture picture, FrameParts& frame);
void moveToEye(FrameParts& frame, Camera camera, float aspect);

}  // namespace stageforge
