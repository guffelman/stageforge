#include "scene/place.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <ranges>
#include <set>
#include <utility>

#include "stagekit/formats/layout.hpp"
#include "stagekit/utility/angles.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;
using Turn = std::array<float, 4>;

constexpr const char* kPlainWeather = "Clear";
constexpr float kFlatTurn = 0.99999F;
constexpr float kStartHalf = 40;
constexpr float kFarthest = 1e6F;
constexpr float kDegrees = 180 / std::numbers::pi_v<float>;

float middle(std::vector<float> values) {
    const auto half = values.begin() + static_cast<std::ptrdiff_t>(values.size() / 2);
    std::ranges::nth_element(values, half);
    return *half;
}

Vec3 middleOf(const std::vector<Vec3>& points) {
    const auto along = [&](float Vec3::* axis) {
        std::vector<float> values;
        std::ranges::transform(points, std::back_inserter(values), axis);
        return middle(std::move(values));
    };
    return {along(&Vec3::x), along(&Vec3::y), along(&Vec3::z)};
}

std::array<std::int16_t, 3> anglesOf(const Turn& turn) {
    const auto& [x, y, z, w] = turn;
    const float rise = 2 * (x * w - y * z);
    if (std::abs(rise) > kFlatTurn) {
        const float heading = 2 * std::atan2(y, w);
        return {stagekit::toAngle(std::copysign(90.0F, rise)),
                stagekit::toAngle(heading * kDegrees), 0};
    }
    return {stagekit::toAngle(std::asin(rise) * kDegrees),
            stagekit::toAngle(std::atan2(2 * (x * z + y * w), 1 - 2 * (x * x + y * y)) * kDegrees),
            stagekit::toAngle(std::atan2(2 * (x * y + z * w), 1 - 2 * (x * x + z * z)) * kDegrees)};
}

Turn turnOf(const Vec3& degrees) {
    const Vec3 half = degrees * (0.5F / kDegrees);
    const float sx = std::sin(half.x);
    const float cx = std::cos(half.x);
    const float sy = std::sin(half.y);
    const float cy = std::cos(half.y);
    const float sz = std::sin(half.z);
    const float cz = std::cos(half.z);
    return {cy * sx * cz + sy * cx * sz, sy * cx * cz - cy * sx * sz, cy * cx * sz - sy * sx * cz,
            cy * cx * cz + sy * sx * sz};
}

Turn normalized(const Turn& turn) {
    const auto& [x, y, z, w] = turn;
    const float size = std::sqrt(x * x + y * y + z * z + w * w);
    return size > 0 ? Turn{x / size, y / size, z / size, w / size} : Turn{0, 0, 0, 1};
}

Vec3 startOf(const stagekit::Place& place) {
    std::set<std::string_view> readable;
    for (const stagekit::PlaceModel& model : place.models) {
        if (model.readable) {
            readable.insert(model.id);
        }
    }
    std::vector<Vec3> all;
    std::vector<Vec3> shown;
    for (const stagekit::PlacedObject& object : place.objects) {
        all.push_back(object.position);
        if (readable.contains(object.model)) {
            shown.push_back(object.position);
        }
    }
    if (all.empty()) {
        return {};
    }
    return middleOf(shown.empty() ? all : shown);
}

}  // namespace

std::optional<PlaceName> PlaceName::read(std::string_view stage) {
    const std::size_t split = stage.find('/');
    if (split == stage.npos) {
        return std::nullopt;
    }
    return PlaceName{std::string(stage.substr(0, split)), std::string(stage.substr(split + 1))};
}

OpenPlace openPlace(const PlaceName& name, const stagekit::Place& place,
                    std::vector<stagekit::Weather> weathers) {
    const Vec3 start = startOf(place);
    OpenPlace out{.name = name,
                  .origin = {std::round(start.x), std::round(start.y), std::round(start.z)},
                  .weathers = std::move(weathers)};
    std::erase_if(out.weathers,
                  [](const stagekit::Weather& weather) { return weather.hours.empty(); });
    for (stagekit::Weather& weather : out.weathers) {
        std::ranges::sort(weather.hours, {}, &stagekit::WeatherHour::hour);
    }
    if (out.weathers.empty()) {
        out.weathers.push_back({kPlainWeather, {stagekit::WeatherHour{}}});
    }
    const Vec3 center = out.inScene(start);
    const Vec3 half = Vec3{1, 1, 1} * (kStartHalf * kUnitsPerMeter);
    out.start = {center - half, center + half};
    std::map<std::string_view, std::size_t> uses;
    for (const stagekit::PlacedObject& object : place.objects) {
        ++uses[object.model];
    }
    for (const stagekit::PlaceModel& model : place.models) {
        out.kinds.push_back({model.id, uses[model.id], model.readable});
        if (!model.lamps.empty()) {
            out.lamps[model.id] = model.lamps;
        }
        if (!model.bounds.empty()) {
            out.sizes[model.id] = {model.bounds.low * kUnitsPerMeter,
                                   model.bounds.high * kUnitsPerMeter};
        }
    }
    return out;
}

Object propFrom(const stagekit::PlacedObject& placed, const OpenPlace& open) {
    Object out;
    out.tag = level::kPropList;
    out.name = placed.model;
    out.model = placed.model;
    out.position = open.inScene(placed.position);
    out.angle = anglesOf(normalized(placed.turn));
    out.scale = placed.scale;
    stagekit::PlacedObject facts = placed;
    facts.nearest = std::fmin(placed.nearest, kFarthest);
    facts.farthest = std::fmin(placed.farthest, kFarthest);
    out.prop = std::make_shared<const stagekit::PlacedObject>(std::move(facts));
    return out;
}

Object ownProp(Object prop, std::string whole) {
    stagekit::PlacedObject facts = *prop.prop;
    facts.id.clear();
    facts.whole = std::move(whole);
    prop.prop = std::make_shared<const stagekit::PlacedObject>(std::move(facts));
    return prop;
}

stagekit::PlacedObject placedFrom(const Object& prop, const OpenPlace& open) {
    stagekit::PlacedObject out = *prop.prop;
    out.position = open.inGame(prop.position);
    out.turn = turnOf(prop.placement().degrees);
    out.scale = prop.scale;
    return out;
}

Scene sceneOf(const OpenPlace& open, const stagekit::Place& place) {
    Scene out(open.name.text(), {{.room = 0, .original = stagekit::Layout().write()}});
    for (const stagekit::PlacedObject& placed : place.objects) {
        out.add(propFrom(placed, open));
    }
    return out;
}

}  // namespace stageforge
