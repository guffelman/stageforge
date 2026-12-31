#include "app/world_frame.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <span>
#include <utility>

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kOriginStep = 200000;
constexpr std::size_t kAcross = 3;
constexpr std::size_t kAlong = 11;
constexpr Vec3 kPlayerHalf{30, 90, 30};
constexpr std::array<float, 4> kPlayerTint{0.35F, 0.80F, 0.45F, kWireMode};

void moveBack(std::span<Instance> instances, const Vec3& origin) {
    for (Instance& instance : instances) {
        instance.place[kAcross] -= origin.x;
        instance.place[kAlong] -= origin.z;
    }
}

}  // namespace

Vec3 renderOrigin(const Vec3& eye) {
    return {std::round(eye.x / kOriginStep) * kOriginStep, 0,
            std::round(eye.z / kOriginStep) * kOriginStep};
}

Instance playerBox(const Vec3& position) {
    const stagekit::Matrix box{
        {kPlayerHalf.x, 0, 0}, {0, kPlayerHalf.y, 0}, {0, 0, kPlayerHalf.z}, position};
    return {box.cells(), kPlayerTint};
}

void addLayers(LayerStream& layers, FrameParts& frame) {
    std::ranges::copy(layers.instances(), std::back_inserter(frame.markers));
    const std::vector<Instance>& points = layers.points();
    std::ranges::copy(points, std::back_inserter(frame.markers));
    std::ranges::transform(points, std::back_inserter(frame.ghosts), [](Instance each) {
        each.tint.back() = kGhostMode;
        return each;
    });
    std::ranges::move(layers.outline(), std::back_inserter(frame.handles));
}

void addWorld(WorldPicture picture, FrameParts& frame) {
    std::ranges::move(picture.groups, std::back_inserter(frame.groups));
    std::ranges::move(picture.plants, std::back_inserter(frame.plants));
    std::ranges::move(picture.boxes, std::back_inserter(frame.markers));
    if (frame.place) {
        std::ranges::move(picture.lamps, std::back_inserter(frame.place->lamps));
    }
}

void moveToEye(FrameParts& frame, Camera camera, float aspect) {
    const Vec3 origin = renderOrigin(camera.eye());
    frame.origin = origin;
    camera.shift(origin * -1.0F);
    frame.camera = camera.view(aspect);
    for (InstanceGroup& group : frame.groups) {
        moveBack(group.instances, origin);
    }
    for (PlantDraw& plants : frame.plants) {
        stagekit::Bounds& box = plants.patch.box;
        box = {box.low - origin, box.high - origin};
    }
    moveBack(frame.markers, origin);
    moveBack(frame.ghosts, origin);
    moveBack(frame.handles, origin);
    if (frame.place) {
        for (stagekit::PlaceLamp& lamp : frame.place->lamps) {
            lamp.position = lamp.position - origin;
        }
    }
}

}  // namespace stageforge
