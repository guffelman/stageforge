#include "scene/place.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <ranges>
#include <set>
#include <utility>

#include "scene/air_tables.hpp"
#include "stagekit/formats/layout.hpp"
#include "stagekit/utility/angles.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;
using Turn = std::array<float, 4>;

constexpr const char* kPlainWeather = "Clear";
constexpr float kFlatTurn = 0.99999F;
constexpr float kStartHalf = 40;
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

std::vector<stagekit::Weather> sorted(std::vector<stagekit::Weather> weathers) {
    std::erase_if(weathers, [](const stagekit::Weather& weather) { return weather.hours.empty(); });
    for (stagekit::Weather& weather : weathers) {
        std::ranges::sort(weather.hours, {}, &stagekit::WeatherHour::hour);
    }
    if (weathers.empty()) {
        weathers.push_back({kPlainWeather, {stagekit::WeatherHour{}}});
    }
    return weathers;
}

stagekit::WorldLight sorted(stagekit::WorldLight light) {
    std::ranges::sort(light.path, {}, &stagekit::SkyLight::hour);
    if (light.exposure) {
        std::ranges::sort(light.exposure->curve, {}, &stagekit::ExposurePoint::need);
    }
    light.vignette = std::clamp(light.vignette, 0.0F, 1.0F);
    return light;
}

Vec3 rounded(const Vec3& at) { return {std::round(at.x), std::round(at.y), std::round(at.z)}; }

stagekit::Bounds around(const Vec3& center) {
    const Vec3 half = Vec3{1, 1, 1} * (kStartHalf * kUnitsPerMeter);
    return {center - half, center + half};
}

std::shared_ptr<const AirTables> airOf(const stagekit::WorldLight& light) {
    return light.air ? std::make_shared<const AirTables>(*light.air) : nullptr;
}

}  // namespace

Turn normalized(const Turn& turn) {
    const auto& [x, y, z, w] = turn;
    const float size = std::sqrt(x * x + y * y + z * z + w * w);
    return size > 0 ? Turn{x / size, y / size, z / size, w / size} : Turn{0, 0, 0, 1};
}

std::optional<PlaceName> PlaceName::read(std::string_view stage) {
    const std::size_t split = stage.find('/');
    if (split == stage.npos) {
        return std::nullopt;
    }
    return PlaceName{std::string(stage.substr(0, split)), std::string(stage.substr(split + 1))};
}

OpenPlace openPlace(const PlaceName& name, const stagekit::Place& place,
                    std::vector<stagekit::Weather> weathers, stagekit::WorldLight light) {
    const Vec3 start = startOf(place);
    OpenPlace out{.name = name,
                  .origin = rounded(start),
                  .weathers = sorted(std::move(weathers)),
                  .light = sorted(std::move(light))};
    out.air = airOf(out.light);
    out.start = around(out.inScene(start));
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

OpenPlace openWorld(const PlaceName& name, std::shared_ptr<const WorldInfo> world,
                    const stagekit::Bounds& bounds, std::vector<stagekit::Weather> weathers,
                    stagekit::WorldLight light) {
    const Vec3 middle = bounds.center();
    OpenPlace out{.name = name,
                  .origin = rounded({middle.x, 0, middle.z}),
                  .weathers = sorted(std::move(weathers)),
                  .light = sorted(std::move(light)),
                  .world = std::move(world)};
    out.air = airOf(out.light);
    out.start = around(out.inScene(middle));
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

ModelName modelOf(const Object& prop) { return {prop.model, prop.prop->variation}; }

Object ownProp(Object prop, std::string whole) {
    stagekit::PlacedObject facts = *prop.prop;
    facts.id.clear();
    facts.whole = std::move(whole);
    prop.prop = std::make_shared<const stagekit::PlacedObject>(std::move(facts));
    return prop;
}

stagekit::PlacedObject placedFrom(const Object& prop, const OpenPlace& open) {
    stagekit::PlacedObject out = *prop.prop;
    const Vec3 before = open.inScene(out.position);
    const Vec3 now = open.inGame(prop.position);
    for (const auto axis : {&Vec3::x, &Vec3::y, &Vec3::z}) {
        if (prop.position.*axis != before.*axis) {
            out.position.*axis = now.*axis;
        }
    }
    if (prop.angle != anglesOf(normalized(out.turn))) {
        out.turn = turnOf(prop.placement().degrees);
    }
    out.scale = prop.scale;
    return out;
}

Scene emptyScene(const PlaceName& name) {
    return {name.text(), {{.room = 0, .original = stagekit::Layout().write()}}};
}

Scene sceneOf(const OpenPlace& open, const stagekit::Place& place) {
    Scene out = emptyScene(open.name);
    for (const stagekit::PlacedObject& placed : place.objects) {
        out.add(propFrom(placed, open));
    }
    return out;
}

}  // namespace stageforge
