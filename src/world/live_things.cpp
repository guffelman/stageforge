#include "world/live_things.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <utility>

#include "scene/place.hpp"
#include "world/stand_ins.hpp"

namespace stageforge {
namespace {

using stagekit::Bounds;
using stagekit::GameThingKind;
using stagekit::Vec3;

constexpr Vec3 kPersonHalf{0.3F, 0.9F, 0.3F};
constexpr Vec3 kVehicleHalf{1, 0.7F, 2.3F};
constexpr Vec3 kObjectHalf{0.35F, 0.35F, 0.35F};

Vec3 usualHalf(GameThingKind kind) {
    switch (kind) {
        case GameThingKind::Person: return kPersonHalf;
        case GameThingKind::Vehicle: return kVehicleHalf;
        case GameThingKind::Object: return kObjectHalf;
    }
    return kObjectHalf;
}

}  // namespace

LiveThings::Changes LiveThings::set(const std::vector<LiveThing>& things, ModelTable& models) {
    const bool isSameList =
        std::ranges::equal(pieces_, things, {}, &Piece::object, &LiveThing::object);
    std::set<ModelId> used;
    pieces_.clear();
    pieces_.reserve(things.size());
    for (const LiveThing& thing : things) {
        Piece& piece = pieces_.emplace_back(Piece{.kind = thing.kind,
                                                  .object = thing.object,
                                                  .stand = thing.stand,
                                                  .place = thing.place,
                                                  .look = thing.look});
        if (!thing.model.id.empty()) {
            piece.model = models.know(thing.model);
            used.insert(*piece.model);
        }
    }
    Changes out{.hasNewModels = !std::ranges::includes(models_, used)};
    models_ = std::move(used);
    if (!isSameList) {
        std::map<std::string, std::size_t, std::less<>> objects;
        for (std::size_t at = 0; at < pieces_.size(); ++at) {
            if (!pieces_[at].object.empty()) {
                objects.emplace(pieces_[at].object, at);
            }
        }
        out.hidesOthers =
            !std::ranges::equal(std::views::keys(objects), std::views::keys(objects_));
        objects_ = std::move(objects);
    }
    return out;
}

const LiveThings::Piece* LiveThings::find(std::string_view object) const {
    const auto found = objects_.find(object);
    return found != objects_.end() ? &pieces_[found->second] : nullptr;
}

void LiveThings::need(ModelTable& models, const Vec3& eye) const {
    for (const Piece& piece : pieces_) {
        if (piece.model) {
            const auto [middle, radius] = ballOf(piece, models);
            const float away = sizesAway(middle, radius, eye);
            models.need(*piece.model, away, away);
        }
    }
}

void LiveThings::clear() { *this = {}; }

Bounds boundsOf(const LiveThings::Piece& piece, const ModelTable& models) {
    if (piece.model && !models.at(*piece.model).bounds.empty()) {
        return models.at(*piece.model).bounds;
    }
    const Vec3 half = usualHalf(piece.kind) * kUnitsPerMeter;
    return {half * -1.0F, half};
}

bool isBoxed(const LiveThings::Piece& piece, const ModelTable& models) {
    return !piece.model || models.at(*piece.model).state == ModelTable::State::Missing;
}

LiveBall ballOf(const LiveThings::Piece& piece, const ModelTable& models) {
    const Bounds bounds = boundsOf(piece, models);
    const float scale =
        std::max({stagekit::length(piece.place.column(0)), stagekit::length(piece.place.column(1)),
                  stagekit::length(piece.place.column(2))});
    return {piece.place.point(bounds.center()), stagekit::length(bounds.size()) * 0.5F * scale};
}

std::vector<Vec3> namelessNear(const LiveThings& things, const ModelTable& models, const Vec3& eye,
                               float reach) {
    std::vector<Vec3> out;
    for (const LiveThings::Piece& piece : things.pieces()) {
        const Bounds bounds = boundsOf(piece, models);
        const Vec3 top = piece.place.point({bounds.center().x, bounds.high.y, bounds.center().z});
        if (!piece.model && stagekit::length(top - eye) <= reach) {
            out.push_back(top);
        }
    }
    std::ranges::sort(out, {}, [&](const Vec3& top) { return stagekit::length(top - eye); });
    return out;
}

}  // namespace stageforge
