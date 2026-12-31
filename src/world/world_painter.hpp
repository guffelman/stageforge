#pragma once

#include <optional>
#include <vector>

#include "scene/camera.hpp"
#include "scene/instance.hpp"
#include "scene/plant_draw.hpp"
#include "stagekit/plugin/weather.hpp"
#include "world/world_stream.hpp"

namespace stageforge {

struct WorldPicture {
    std::vector<InstanceGroup> groups;
    std::vector<Instance> boxes;
    std::vector<PlantDraw> plants;
    std::vector<stagekit::PlaceLamp> lamps;
    std::size_t objects = 0;
};

struct WorldLook {
    CameraView camera;
    float hour = 12;
    bool showsMissing = false;
    float shadowReach = 0;
    bool operator==(const WorldLook&) const = default;
};

[[nodiscard]] WorldPicture paintWorld(WorldStream& stream, const WorldLook& look);
[[nodiscard]] WorldPicture paintLive(const WorldStream& stream, const WorldLook& look);

class WorldPainting {
public:
    [[nodiscard]] WorldPicture paint(WorldStream& stream, const WorldLook& look);

private:
    WorldLook look_;
    WorldStream::Version version_;
    bool isSeen_ = false;
    std::optional<WorldPicture> kept_;
};

class LivePainting {
public:
    bool update(const WorldStream& stream, const WorldLook& look);
    [[nodiscard]] const WorldPicture& picture() const { return picture_; }

private:
    WorldPicture picture_;
};

}  // namespace stageforge
