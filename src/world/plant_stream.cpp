#include "world/plant_stream.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "scene/place.hpp"
#include "world/stand_ins.hpp"
#include "world/world_source.hpp"

namespace stageforge {
namespace {

using stagekit::Bounds;
using stagekit::Vec3;

constexpr float kReach = 200 * kUnitsPerMeter;
constexpr float kKeep = 260 * kUnitsPerMeter;
constexpr float kAhead = 40 * kUnitsPerMeter;
constexpr float kUnknownRadius = 0.5F * kUnitsPerMeter;

Vec3 nearestPoint(const Bounds& box, const Vec3& eye) {
    return {std::clamp(eye.x, box.low.x, box.high.x), std::clamp(eye.y, box.low.y, box.high.y),
            std::clamp(eye.z, box.low.z, box.high.z)};
}

}  // namespace

float distanceTo(const Bounds& box, const Vec3& eye) {
    return stagekit::length({std::fmax(std::fmax(box.low.x - eye.x, eye.x - box.high.x), 0.0F),
                             std::fmax(std::fmax(box.low.y - eye.y, eye.y - box.high.y), 0.0F),
                             std::fmax(std::fmax(box.low.z - eye.z, eye.z - box.high.z), 0.0F)});
}

void PlantStream::clear() {
    wanted_.clear();
    held_.clear();
    sizes_.clear();
    full_ = false;
}

void PlantStream::choose(std::vector<PlantSpot> near, std::size_t limit) {
    std::erase_if(near, [&](const PlantSpot& spot) {
        return spot.distance > (held_.contains(spot.region) ? kKeep : kReach);
    });
    std::ranges::stable_sort(near, {}, &PlantSpot::distance);
    wanted_.clear();
    full_ = false;
    std::size_t used = 0;
    std::vector<RegionId> unread;
    for (const PlantSpot& spot : near) {
        const auto size = sizes_.find(spot.region);
        used += size != sizes_.end() ? size->second : 0;
        if (used > limit && !wanted_.empty()) {
            full_ = true;
            break;
        }
        wanted_.insert(spot.region);
        if (!held_.contains(spot.region)) {
            unread.push_back(spot.region);
        }
    }
    std::erase_if(held_, [&](const auto& held) {
        if (wanted_.contains(held.first)) {
            return false;
        }
        source_.dropPlants(held.first);
        return true;
    });
    source_.readPlants(std::move(unread));
}

void PlantStream::receive(const PlantBlock& block, ModelTable& models) {
    sizes_[block.region] = block.bytes();
    if (!wanted_.contains(block.region)) {
        source_.dropPlants(block.region);
        return;
    }
    std::vector<Patch>& patches = held_[block.region];
    patches.clear();
    for (const PlantPatch& patch : block.patches) {
        patches.push_back({patch, models.know(ModelName{patch.model, {}})});
    }
}

void PlantStream::need(ModelTable& models, const Vec3& eye, float sight) const {
    for (const auto& [region, patches] : held_) {
        for (const Patch& patch : patches) {
            const Vec3 near = nearestPoint(patch.about.box, eye);
            if (stagekit::length(near - eye) > patch.about.farthest * sight + kAhead) {
                continue;
            }
            const Bounds& bounds = models.at(patch.model).bounds;
            const float radius =
                bounds.empty() ? kUnknownRadius : stagekit::length(bounds.size()) * 0.5F;
            const float away = sizesAway(near, radius * patch.about.sizes[1], eye);
            models.need(patch.model, away, away);
        }
    }
}

std::size_t PlantStream::bytes() const {
    std::size_t out = 0;
    for (const auto& [region, patches] : held_) {
        out += sizes_.at(region);
    }
    return out;
}

}  // namespace stageforge
