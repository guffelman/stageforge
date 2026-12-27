#pragma once

#include <map>
#include <optional>
#include <string>
#include <unordered_map>
#include <string_view>
#include <vector>

#include "scene/level.hpp"
#include "scene/day_light.hpp"
#include "stagekit/plugin/worlds.hpp"

namespace stageforge {

inline constexpr float kUnitsPerMeter = 100;

struct PlaceName {
    std::string game;
    std::string place;

    [[nodiscard]] static std::optional<PlaceName> read(std::string_view stage);
    [[nodiscard]] std::string text() const { return game + '/' + place; }
};

struct PlaceEntry {
    std::string stage;
    std::string title;
    std::size_t objects = 0;
};

struct PropKind {
    std::string model;
    std::size_t uses = 0;
    bool readable = false;
};

struct OpenPlace {
    PlaceName name;
    std::vector<PropKind> kinds;
    stagekit::Vec3 origin;
    std::unordered_map<std::string, stagekit::Bounds> sizes;
    stagekit::Bounds start;
    std::unordered_map<std::string, std::vector<stagekit::PlaceLamp>> lamps;
    std::vector<stagekit::Weather> weathers;

    [[nodiscard]] stagekit::Vec3 inGame(const stagekit::Vec3& position) const {
        return position * (1 / kUnitsPerMeter) + origin;
    }
    [[nodiscard]] stagekit::Vec3 inScene(const stagekit::Vec3& position) const {
        return (position - origin) * kUnitsPerMeter;
    }
};

[[nodiscard]] OpenPlace openPlace(const PlaceName& name, const stagekit::Place& place,
                                  std::vector<stagekit::Weather> weathers);
[[nodiscard]] Scene sceneOf(const OpenPlace& open, const stagekit::Place& place);
[[nodiscard]] Object propFrom(const stagekit::PlacedObject& placed, const OpenPlace& open);
[[nodiscard]] stagekit::PlacedObject placedFrom(const Object& prop, const OpenPlace& open);
[[nodiscard]] Object ownProp(Object prop, std::string whole);

}  // namespace stageforge
