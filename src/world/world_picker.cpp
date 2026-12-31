#include "world/world_picker.hpp"

#include <algorithm>
#include <cmath>

#include "scene/hit.hpp"
#include "world/world_info.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

struct Near {
    float distance = 0;
    StockRef object;
    stagekit::Bounds bounds;
    const SolidShape* shape = nullptr;
    const stagekit::Matrix* place = nullptr;
};

std::optional<float> hitBall(const Ray& ray, const Vec3& middle, float radius) {
    const float size = stagekit::length(ray.direction);
    const Vec3 toward = middle - ray.origin;
    const float along = stagekit::dot(toward, ray.direction) / size;
    const float off = stagekit::dot(toward, toward) - along * along;
    if (off > radius * radius || along < -radius) {
        return std::nullopt;
    }
    return std::fmax(along - std::sqrt(radius * radius - off), 0.0F) / size;
}

std::optional<float> hitModel(const Ray& ray, const stagekit::Bounds& bounds,
                              const SolidShape* shape) {
    const auto box = hitBox(ray, bounds.center(), bounds.size() * 0.5F + Vec3{1, 1, 1});
    return box && shape != nullptr ? hitShape(ray, *shape) : box;
}

bool isDrawn(const LiveThings::Piece& piece, const ModelTable& models) {
    return isBoxed(piece, models) || models.at(*piece.model).isComplete();
}

bool isPickable(const ModelTable::Model& model, const StockPick& pick) {
    return model.isComplete() || (pick.boxes && model.state == ModelTable::State::Missing);
}

bool isInside(const stagekit::Bounds& bounds, const stagekit::Matrix& place, const ScreenBox& area,
              const CameraView& camera) {
    for (unsigned corner = 0; corner < 8; ++corner) {
        const Vec3 own{(corner & 1U) != 0 ? bounds.high.x : bounds.low.x,
                       (corner & 2U) != 0 ? bounds.high.y : bounds.low.y,
                       (corner & 4U) != 0 ? bounds.high.z : bounds.low.z};
        const auto point = camera.project(place.point(own));
        if (!point || !area.contains(*point)) {
            return false;
        }
    }
    return true;
}

}  // namespace

std::optional<StockHit> hitWorld(WorldStream& stream, const Ray& ray, const StockPick& pick) {
    std::vector<Near> near;
    for (const RegionId id : stream.active()) {
        const WorldStream::Region& region = stream.at(id);
        const RegionBlock& block = *region.block;
        if (block.objects.empty() || !stream.mayShow(region) ||
            !hitBox(ray, block.bounds.center(), block.bounds.size() * 0.5F)) {
            continue;
        }
        for (std::uint32_t at = 0; at < block.spots.size(); ++at) {
            const RegionBlock::Spot& spot = block.spots[at];
            const auto distance = hitBall(ray, spot.middle, spot.radius);
            if (!distance || *distance > pick.farthest || region.taken[at] ||
                !stream.isShown(region, at)) {
                continue;
            }
            const ModelTable::Model& model = stream.models().at(region.models[spot.model]);
            if (isPickable(model, pick)) {
                near.push_back(
                    {*distance, {id, at}, model.bounds, model.shape.get(), &block.places[at]});
            }
        }
    }
    for (const auto& [name, ref] : stream.livePlaces()) {
        const LiveThings::Piece* piece = stream.live().find(name);
        if (piece == nullptr || !isDrawn(*piece, stream.models())) {
            continue;
        }
        const auto [middle, radius] = ballOf(*piece, stream.models());
        const auto distance = hitBall(ray, middle, radius);
        if (distance && *distance <= pick.farthest) {
            const SolidShape* shape =
                piece->model ? stream.models().at(*piece->model).shape.get() : nullptr;
            near.push_back(
                {*distance, ref, boundsOf(*piece, stream.models()), shape, &piece->place});
        }
    }
    std::ranges::sort(near, {}, &Near::distance);
    std::optional<StockHit> best;
    for (const Near& one : near) {
        if (best && one.distance > best->distance) {
            break;
        }
        const auto hit = hitModel(ray.inside(*one.place), one.bounds, one.shape);
        if (hit && *hit <= pick.farthest && (!best || *hit < best->distance)) {
            best = {*hit, one.object};
        }
    }
    return best;
}

std::vector<StockRef> stockInside(WorldStream& stream, const ScreenBox& area,
                                  const CameraView& camera, std::size_t limit) {
    std::vector<StockRef> out;
    for (const RegionId id : stream.active()) {
        const WorldStream::Region& region = stream.at(id);
        const RegionBlock& block = *region.block;
        if (!stream.mayShow(region)) {
            continue;
        }
        for (std::uint32_t at = 0; at < block.spots.size() && out.size() < limit; ++at) {
            const RegionBlock::Spot& spot = block.spots[at];
            if (region.taken[at] || !camera.sees(spot.middle, spot.radius) ||
                !stream.isShown(region, at) ||
                !stream.models().at(region.models[spot.model]).isComplete()) {
                continue;
            }
            const stagekit::Bounds& bounds = stream.models().at(region.models[spot.model]).bounds;
            if (isInside(bounds, block.places[at], area, camera)) {
                out.push_back({id, at});
            }
        }
    }
    for (const auto& [name, ref] : stream.livePlaces()) {
        const LiveThings::Piece* piece = stream.live().find(name);
        if (piece != nullptr && out.size() < limit && isDrawn(*piece, stream.models()) &&
            isInside(boundsOf(*piece, stream.models()), piece->place, area, camera)) {
            out.push_back(ref);
        }
    }
    return out;
}

std::vector<StockRef> wholeOf(const WorldStream& stream, const StockRef& piece) {
    const std::string& whole = stream.object(piece)->whole;
    std::vector<StockRef> out;
    if (!whole.empty()) {
        for (std::optional<RegionId> at = piece.region; at;
             at = stream.info().regions.parent(*at)) {
            const WorldStream::Region* region = stream.find(*at);
            if (region == nullptr || !region->active) {
                break;
            }
            const auto found = region->block->wholes.find(whole);
            if (found == region->block->wholes.end()) {
                continue;
            }
            for (const std::uint32_t index : found->second) {
                if (StockRef{*at, index} != piece) {
                    out.push_back({*at, index});
                }
            }
        }
    }
    out.push_back(piece);
    return out;
}

}  // namespace stageforge
