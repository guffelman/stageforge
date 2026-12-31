#include "world/region_block.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <functional>
#include <utility>

#include "assets/model_name.hpp"

namespace stageforge {
namespace {

using stagekit::Bounds;
using stagekit::Matrix;
using stagekit::PlacedObject;
using stagekit::Vec3;

constexpr float kUnknownHalf = 0.35F;

Bounds shownBounds(const stagekit::PlaceModel& model) {
    if (!model.bounds.empty()) {
        return {model.bounds.low * kUnitsPerMeter, model.bounds.high * kUnitsPerMeter};
    }
    const Vec3 half = Vec3{1, 1, 1} * (kUnknownHalf * kUnitsPerMeter);
    return {half * -1.0F, half};
}

std::size_t bytesOf(const PlacedObject& object) {
    std::size_t out = sizeof(PlacedObject) + sizeof(RegionBlock::Spot) + sizeof(Matrix) + 64 +
                      object.id.capacity() + object.whole.capacity() + object.model.capacity() +
                      object.variation.capacity() + object.region.capacity() +
                      object.parent.capacity();
    for (const auto& [name, value] : object.facts) {
        out += sizeof(object.facts[0]) + name.capacity() + value.capacity();
    }
    return out;
}

}  // namespace

bool hasSpot(const PlacedObject& object) {
    const auto& [x, y, z] = object.position;
    const auto& scale = object.scale;
    return std::isfinite(x + y + z) && std::isfinite(scale.x + scale.y + scale.z) &&
           std::ranges::all_of(object.turn, [](float part) { return std::isfinite(part); });
}

Matrix placeOf(const PlacedObject& object, const OpenPlace& open) {
    const auto [x, y, z, w] = normalized(object.turn);
    const Vec3 right{1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w)};
    const Vec3 up{2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w)};
    const Vec3 ahead{2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y)};
    return {right * object.scale.x, up * object.scale.y, ahead * object.scale.z,
            open.inScene(object.position)};
}

std::shared_ptr<const RegionBlock> buildBlock(RegionId region, stagekit::Place place,
                                              const OpenPlace& open) {
    auto out = std::make_shared<RegionBlock>();
    out->region = region;
    out->problems = std::move(place.problems);
    out->models = std::move(place.models);
    out->variations.resize(out->models.size());
    std::unordered_map<ModelName, std::uint32_t, ModelNameHash> models;
    for (std::uint32_t index = 0; index < out->models.size(); ++index) {
        models.emplace(ModelName{out->models[index].id, {}}, index);
    }
    const auto modelOf = [&](const PlacedObject& object) {
        const auto [found, isNew] = models.emplace(ModelName{object.model, object.variation},
                                                   static_cast<std::uint32_t>(out->models.size()));
        if (isNew) {
            const auto plain = models.find({object.model, {}});
            out->models.push_back(plain != models.end() && plain != found
                                      ? out->models[plain->second]
                                      : stagekit::PlaceModel{.id = object.model});
            out->variations.push_back(object.variation);
        }
        return found->second;
    };
    if (const std::size_t lost = std::erase_if(place.objects, std::not_fn(hasSpot))) {
        out->problems.push_back(std::format("{} objects have no position", lost));
    }
    out->objects = std::move(place.objects);
    out->spots.reserve(out->objects.size());
    out->places.reserve(out->objects.size());
    out->ids.reserve(out->objects.size());
    for (std::uint32_t index = 0; index < out->objects.size(); ++index) {
        const PlacedObject& object = out->objects[index];
        const std::uint32_t model = modelOf(object);
        const Bounds bounds = shownBounds(out->models[model]);
        const Matrix& at = out->places.emplace_back(placeOf(object, open));
        const float scale = std::max(
            {std::fabs(object.scale.x), std::fabs(object.scale.y), std::fabs(object.scale.z)});
        const RegionBlock::Spot& spot = out->spots.emplace_back(
            RegionBlock::Spot{.position = at.column(3),
                              .nearest = std::fmin(object.nearest, kFarthest) * kUnitsPerMeter,
                              .farthest = std::fmin(object.farthest, kFarthest) * kUnitsPerMeter,
                              .middle = at.point(bounds.center()),
                              .radius = stagekit::length(bounds.size()) * 0.5F * scale,
                              .model = model});
        const Vec3 half = Vec3{1, 1, 1} * spot.radius;
        out->bounds.merge({spot.middle - half, spot.middle + half});
        out->farthest = std::fmax(out->farthest, spot.farthest);
        out->ids.emplace(object.id, index);
        if (!object.whole.empty()) {
            out->wholes[object.whole].push_back(index);
        }
        out->bytes += bytesOf(object);
    }
    return out;
}

}  // namespace stageforge
