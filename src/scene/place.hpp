#pragma once

#include <array>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "assets/model_name.hpp"
#include "scene/day_light.hpp"
#include "scene/level.hpp"
#include "scene/place_axes.hpp"
#include "stagekit/plugin/worlds.hpp"

namespace stageforge {

inline constexpr float kUnitsPerMeter = 100;
inline constexpr float kFarthest = 1e6F;

struct WorldInfo;

struct PlaceName {
    std::string game;
    std::string place;

    [[nodiscard]] static std::optional<PlaceName> read(std::string_view stage);
    [[nodiscard]] std::string text() const { return game + '/' + place; }
    [[nodiscard]] bool isWorld() const { return place.empty(); }
};

struct PlaceEntry {
    std::string stage;
    std::string title;
    std::size_t objects = 0;
    bool isInWorld = false;
    std::string group;
};

struct PropKind {
    std::string model;
    std::size_t uses = 0;
    bool readable = false;
};

struct Stand {
    stagekit::Vec3 position;
    std::array<float, 4> turn{0, 0, 0, 1};
    stagekit::Vec3 scale{1, 1, 1};
};

struct OpenPlace {
    PlaceName name;
    std::vector<PropKind> kinds;
    stagekit::Vec3 origin;
    PlaceAxes axes;
    std::unordered_map<std::string, stagekit::Bounds> sizes;
    stagekit::Bounds start;
    std::unordered_map<std::string, std::vector<stagekit::PlaceLamp>> lamps;
    std::vector<stagekit::Weather> weathers;
    stagekit::WorldLight light;
    std::shared_ptr<const AirTables> air;
    std::shared_ptr<const WorldInfo> world;

    [[nodiscard]] stagekit::Vec3 inGame(const stagekit::Vec3& position) const {
        return position * (1 / kUnitsPerMeter) + origin;
    }
    [[nodiscard]] stagekit::Vec3 inScene(const stagekit::Vec3& position) const {
        return (position - origin) * kUnitsPerMeter;
    }
};

[[nodiscard]] std::array<float, 4> normalized(const std::array<float, 4>& turn);
[[nodiscard]] OpenPlace openWorld(const PlaceName& name, std::shared_ptr<const WorldInfo> world,
                                  const stagekit::Bounds& bounds,
                                  std::vector<stagekit::Weather> weathers,
                                  stagekit::WorldLight light = {});
[[nodiscard]] OpenPlace openPlace(const PlaceName& name, const stagekit::Place& place,
                                  std::vector<stagekit::Weather> weathers,
                                  stagekit::WorldLight light = {});
[[nodiscard]] Scene emptyScene(const PlaceName& name);
[[nodiscard]] Scene sceneOf(const OpenPlace& open, const stagekit::Place& place);
[[nodiscard]] Object propFrom(const stagekit::PlacedObject& placed, const OpenPlace& open);
[[nodiscard]] stagekit::PlacedObject placedFrom(const Object& prop, const OpenPlace& open);
[[nodiscard]] ModelName modelOf(const Object& prop);
[[nodiscard]] Object ownProp(Object prop, std::string whole);

}  // namespace stageforge
