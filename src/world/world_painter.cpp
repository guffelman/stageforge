#include "world/world_painter.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "scene/lamp_grid.hpp"
#include "scene/own_look.hpp"
#include "scene/place_light.hpp"
#include "world/plant_block.hpp"

namespace stageforge {
namespace {

using stagekit::Bounds;
using stagekit::Matrix;
using stagekit::Vec3;

constexpr float kShadowSizes = 60;
constexpr float kLampSight = LampGrid::kCell * LampGrid::kSide / 2;
constexpr float kMarkerHalf = 35;
constexpr float kMinHalf = 8;
constexpr std::array<float, 4> kMissingTint{0.42F, 0.50F, 0.58F, kWireMode};

bool castsIntoView(const Vec3& middle, float radius, const WorldLook& look) {
    return stagekit::length(middle - look.camera.eye) - radius <
           std::fmin(shadowSight(look.shadowReach), radius * kShadowSizes);
}

void addLamps(const ModelTable::Model& model, const Matrix& place, const WorldLook& look,
              WorldPicture& out) {
    for (const stagekit::PlaceLamp& lamp : model.lamps) {
        if (!lamp.isLit(look.hour)) {
            continue;
        }
        const stagekit::PlaceLamp stood = standing(lamp, place);
        const Vec3 away = stood.position - look.camera.eye;
        if (std::fmax(std::fabs(away.x), std::fabs(away.z)) < kLampSight) {
            out.lamps.push_back(stood);
        }
    }
}

Instance boxAround(const Matrix& place, const Bounds& bounds) {
    const Vec3 center = bounds.empty() ? Vec3{} : bounds.center();
    const Vec3 half =
        bounds.empty() ? Vec3{kMarkerHalf, kMarkerHalf, kMarkerHalf} : bounds.size() * 0.5F;
    const Matrix box{{std::fmax(half.x, kMinHalf), 0, 0},
                     {0, std::fmax(half.y, kMinHalf), 0},
                     {0, 0, std::fmax(half.z, kMinHalf)},
                     center};
    return {(place * box).cells(), kMissingTint};
}

void paintPlants(const WorldStream& stream, const WorldLook& look, WorldPicture& out) {
    for (const auto& [region, patches] : stream.plants().held()) {
        for (const PlantStream::Patch& patch : patches) {
            const ModelTable::Model& model = stream.models().at(patch.model);
            PlantPatch shown = patch.about;
            shown.nearest *= stream.sight();
            shown.fadeFrom *= stream.sight();
            shown.farthest *= stream.sight();
            shown.count = shownPieces(shown, distanceTo(shown.box, look.camera.eye));
            const Vec3 half = shown.box.size() * 0.5F;
            const float radius =
                stagekit::length(half) + stagekit::length(model.bounds.size()) * shown.sizes[1];
            if (shown.count > 0 && model.isComplete() &&
                look.camera.sees(shown.box.low + half, radius)) {
                out.plants.push_back({region, std::move(shown)});
            }
        }
    }
}

class Painter {
public:
    Painter(WorldStream& stream, const WorldLook& look, WorldPicture& out)
        : stream_(stream), look_(look), out_(out) {}

    void paint(const WorldStream::Region& region) {
        const RegionBlock& block = *region.block;
        slots_.assign(block.models.size(), kNoSlot);
        for (std::uint32_t at = 0; at < block.spots.size(); ++at) {
            const RegionBlock::Spot& spot = block.spots[at];
            if (region.taken[at] || !stream_.isShown(region, at)) {
                continue;
            }
            const ModelTable::Model& model = stream_.models().at(region.models[spot.model]);
            addLamps(model, block.places[at], look_, out_);
            if (!look_.camera.sees(spot.middle, spot.radius) &&
                !castsIntoView(spot.middle, spot.radius, look_)) {
                continue;
            }
            if (model.isComplete()) {
                groupFor(region.models[spot.model], spot.model, model)
                    .instances.push_back(
                        {.place = block.places[at].cells(), .ambient = ownLook(block.objects[at])});
                ++out_.objects;
            } else if (look_.showsMissing && model.state == ModelTable::State::Missing) {
                out_.boxes.push_back(boxAround(block.places[at], model.bounds));
            }
        }
    }

private:
    static constexpr std::size_t kNoSlot = ~std::size_t{0};

    InstanceGroup& groupFor(ModelId model, std::uint32_t local, const ModelTable::Model& about) {
        std::size_t& slot = slots_[local];
        if (slot == kNoSlot) {
            const auto [found, isNew] = groups_.try_emplace(model, out_.groups.size());
            if (isNew) {
                out_.groups.push_back(
                    {.key = about.key, .light = LightKind::Place, .sight = stream_.detailSight()});
            }
            slot = found->second;
        }
        return out_.groups[slot];
    }

    WorldStream& stream_;
    const WorldLook& look_;
    WorldPicture& out_;
    std::vector<std::size_t> slots_;
    std::unordered_map<ModelId, std::size_t> groups_;
};

bool isSame(const WorldPicture& one, const WorldPicture& other) {
    return one.boxes == other.boxes &&
           std::ranges::equal(one.groups, other.groups,
                              [](const InstanceGroup& a, const InstanceGroup& b) {
                                  return a.key == b.key && a.instances == b.instances;
                              }) &&
           std::ranges::equal(one.lamps, other.lamps, {}, &stagekit::PlaceLamp::position,
                              &stagekit::PlaceLamp::position);
}

}  // namespace

WorldPicture paintWorld(WorldStream& stream, const WorldLook& look) {
    WorldPicture out;
    Painter painter(stream, look, out);
    for (const RegionId id : stream.active()) {
        const WorldStream::Region& region = stream.at(id);
        if (!region.block->objects.empty() && stream.mayShow(region)) {
            painter.paint(region);
        }
    }
    paintPlants(stream, look, out);
    return out;
}

WorldPicture paintLive(const WorldStream& stream, const WorldLook& look) {
    WorldPicture out;
    std::unordered_map<ModelId, std::size_t> groups;
    for (const LiveThings::Piece& piece : stream.live().pieces()) {
        const ModelTable::Model* model = piece.model ? &stream.models().at(*piece.model) : nullptr;
        if (model != nullptr) {
            addLamps(*model, piece.place, look, out);
        }
        const auto [middle, radius] = ballOf(piece, stream.models());
        if (!look.camera.sees(middle, radius) && !castsIntoView(middle, radius, look)) {
            continue;
        }
        if (model == nullptr || model->state == ModelTable::State::Missing) {
            out.boxes.push_back(boxAround(piece.place, boundsOf(piece, stream.models())));
        } else if (model->isComplete()) {
            const auto [found, isNew] = groups.try_emplace(*piece.model, out.groups.size());
            if (isNew) {
                out.groups.push_back(
                    {.key = model->key, .light = LightKind::Place, .sight = stream.detailSight()});
            }
            out.groups[found->second].instances.push_back(
                {.place = piece.place.cells(), .ambient = piece.look});
            ++out.objects;
        }
    }
    return out;
}

WorldPicture WorldPainting::paint(WorldStream& stream, const WorldLook& look) {
    if (!isSeen_ || look != look_ || stream.version() != version_) {
        isSeen_ = true;
        look_ = look;
        version_ = stream.version();
        kept_.reset();
        return paintWorld(stream, look);
    }
    if (!kept_) {
        kept_ = paintWorld(stream, look);
    }
    return *kept_;
}

bool LivePainting::update(const WorldStream& stream, const WorldLook& look) {
    WorldPicture next = paintLive(stream, look);
    const bool isChanged = !isSame(picture_, next);
    picture_ = std::move(next);
    return isChanged;
}

}  // namespace stageforge
