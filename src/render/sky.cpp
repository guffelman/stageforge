#include "render/sky.hpp"

#include <algorithm>
#include <cmath>

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kFps = 30;
constexpr float kDrift = 0.0005F;
// The game lowers the sky a little as the camera climbs.
constexpr float kHorizonPull = 0.09F;
constexpr float kSunDistance = 8000;
constexpr float kMaxStep = 0.25F;
// Two textures on each cloud layer, with the speeds of the game's d_a_vrbox2.
constexpr std::array<std::array<float, 2>, 2> kCloudSpeeds{{{1, 1.75F}, {4.4F, 2.2F}}};

Instance placeAt(const Vec3& at) {
    Instance out;
    out.place = {1, 0, 0, at.x, 0, 1, 0, at.y, 0, 0, 1, at.z};
    return out;
}

Instance billboard(const Vec3& at, const Vec3& toward, float size) {
    const Vec3 z = toward * -1;
    const Vec3 x = stagekit::normalized(Vec3{toward.z, 0, -toward.x});
    const Vec3 y = stagekit::cross(z, x);
    Instance out;
    out.place = stagekit::Matrix(x * size, y * size, z * size, at).cells();
    return out;
}

}  // namespace

Sky::Sky(stratus::Device& device, const SkyData& data)
    : dome_(device, data.dome),
      haze_(device, data.haze),
      clouds_(device, data.clouds),
      cloudMaterials_(data.clouds.vertexMaterials) {
    if (data.sun) {
        sun_.emplace(device, *data.sun);
    }
}

void Sky::setColors(const RoomLight& light) {
    const SkyColors& sky = light.sky;
    dome_.pixelMaterial(0).colors[0] = sky.dome;
    if (dome_.materialCount() > 1) {
        dome_.pixelMaterial(1).colors[0] = sky.innerHaze;
    }
    haze_.pixelMaterial(0).colors[0] = sky.outerHaze;
    for (std::size_t index = 0; index < clouds_.materialCount(); ++index) {
        PixelMaterial& material = clouds_.pixelMaterial(index);
        material.konst[0] = sky.cloudBase;
        material.colors[0] = sky.cloudShade;
    }
    if (!sun_) {
        return;
    }
    const std::array<float, 3> sunAlpha{1, light.sun.low, 1 - light.sun.low};
    for (std::size_t index = 0; index < sun_->materialCount(); ++index) {
        const float alpha = (index < sunAlpha.size() ? sunAlpha[index] : 1) * light.sun.strength;
        PixelMaterial& material = sun_->pixelMaterial(index);
        material.colors[0] = light.sun.core;
        material.konst[0] = light.sun.glow;
        material.colors[0][3] = alpha;
        material.konst[0][3] = alpha;
    }
}

void Sky::moveClouds(const SkyFrame& frame) {
    const float step = std::clamp(frame.seconds - seconds_, 0.0F, kMaxStep);
    seconds_ = frame.seconds;
    const Wind& wind = frame.light.wind;
    const Vec3 ahead =
        stagekit::normalized(Vec3{-frame.camera.rows[2][0], 0, -frame.camera.rows[2][2]});
    const float across = std::cos(wind.heading) * ahead.x - std::sin(wind.heading) * ahead.z;
    drift_ += across * kDrift * wind.strength * step * kFps;
    const std::size_t count = std::min(cloudMaterials_.size(), kCloudSpeeds.size());
    for (std::size_t material = 0; material < count; ++material) {
        for (std::size_t matrix = 0; matrix < 2; ++matrix) {
            const float moved = cloudMaterials_[material].matrices[matrix * 2][3] +
                                drift_ * kCloudSpeeds[material][matrix];
            clouds_.vertexMaterial(material).matrices[matrix * 2][3] = std::fmod(moved, 1.0F);
        }
    }
}

void Sky::update(stratus::CommandList& commands, const SkyFrame& frame) {
    setColors(frame.light);
    moveClouds(frame);
    dome_.writePixelMaterials(commands);
    haze_.writePixelMaterials(commands);
    clouds_.writeVertexMaterials(commands);
    clouds_.writePixelMaterials(commands);
    if (!sun_) {
        return;
    }
    if (frame.light.sun.low > 0) {
        sun_->animate(frame.seconds);
    }
    sun_->writeVertexMaterials(commands);
    sun_->writePixelMaterials(commands);
}

std::vector<SkyLayer> Sky::layers(const SkyFrame& frame) const {
    if (!frame.light.sky.visible) {
        return {};
    }
    Vec3 center = frame.camera.eye;
    center.y -= (center.y - frame.light.seaLevel) * kHorizonPull;
    std::vector<SkyLayer> out{{&dome_, placeAt(center)}};
    if (sun_ && frame.light.sun.strength > 0) {
        const Vec3 toward = frame.light.sun.toward;
        out.push_back({&*sun_, billboard(frame.camera.eye + toward * kSunDistance, toward,
                                         1 + 0.2F * frame.light.sun.set)});
    }
    out.push_back({&clouds_, placeAt(center)});
    out.push_back({&haze_, placeAt(center)});
    return out;
}

}  // namespace stageforge
