#include "editor/landscaper.hpp"

#include <algorithm>
#include <cmath>
#include <memory>

#include "courage/level/layout_patch.hpp"
#include "courage/stage/ready_pieces.hpp"
#include "scene/level.hpp"
#include "stagekit/utility/angles.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kTouching = 50;

std::vector<const Object*> landsOf(const Scene& scene) {
    std::vector<const Object*> out;
    for (const auto& [id, object] : scene.objects()) {
        if (object.land) {
            out.push_back(&object);
        }
    }
    return out;
}

OpenSides openSides(const Object& land, const std::vector<const Object*>& lands) {
    const auto hasLandAt = [&](float x, float z) {
        const Vec3 center = land.placement().matrix().point({x, 0, z});
        return std::ranges::any_of(lands, [&](const Object* other) {
            return std::hypot(other->position.x - center.x, other->position.z - center.z) <
                   kTouching;
        });
    };
    constexpr float kNext = 2 * Land::kHalfSize;
    return {hasLandAt(-kNext, 0), hasLandAt(kNext, 0), hasLandAt(0, -kNext), hasLandAt(0, kNext)};
}

void carry(const Object& before, const Land& after, std::vector<Object>& objects) {
    const stagekit::Matrix place = before.placement().matrix();
    const stagekit::Matrix inside = place.inverse();
    for (Object& object : objects) {
        const Vec3 at = inside.point(object.position);
        if (const auto height = before.land->height(at.x, at.z)) {
            object.position = place.point({at.x, at.y + *after.height(at.x, at.z) - *height, at.z});
        }
    }
}

std::string nameOf(const PlantChoice& choice) {
    if (const auto* piece = std::get_if<PiecePlant>(&choice)) {
        return piece->title;
    }
    return stagekit::readyPiece(std::get<ReadyPlant>(choice).name).front().name;
}

std::vector<Object> plantsAt(const ReadyPlant& plant, const std::vector<stagekit::Placement>& spots,
                             std::size_t file) {
    const stagekit::PieceActor& actor = stagekit::readyPiece(plant.name).front();
    std::vector<Object> out;
    for (const stagekit::Placement& spot : spots) {
        Object& object = out.emplace_back();
        object.name = actor.name;
        object.tag = level::everyLayerList(actor.list);
        object.params = actor.params;
        object.angle = actor.angle;
        object.angle[1] = stagekit::toAngle(spot.degrees.y);
        object.position = spot.position;
        object.file = file;
    }
    return out;
}

}  // namespace

void Landscaper::shape(const Landscape& landscape, bool preview) {
    const Scene& scene = document_.scene();
    const std::vector<const Object*> lands = landsOf(scene);
    if (lands.empty()) {
        stagekit::fail("add land first");
    }
    std::vector<Object> carried;
    for (const auto& [id, object] : scene.objects()) {
        if (!object.land && !object.isFixed() && !object.onlyInGame) {
            carried.push_back(object);
        }
    }
    std::vector<Object> after;
    for (const Object* land : lands) {
        Object shaped = *land;
        shaped.land = std::make_shared<const Land>(
            makeLand(landscape, land->position, openSides(*land, lands)));
        carry(*land, *shaped.land, carried);
        after.push_back(std::move(shaped));
    }
    loader_.draftModels(document_.folder(), after);
    after.insert(after.end(), carried.begin(), carried.end());
    document_.preview(after);
    if (!preview) {
        document_.finishPreview();
    }
}

std::vector<const Object*> Landscaper::planted(const PlantChoice& choice) const {
    std::vector<const Object*> out;
    for (const auto& [id, object] : document_.scene().objects()) {
        if (object.name == nameOf(choice) && !object.onlyInGame) {
            out.push_back(&object);
        }
    }
    return out;
}

void Landscaper::plant(const PlantChoice& choice, Planting planting) {
    const Scene& scene = document_.scene();
    const std::vector<const Object*> lands = landsOf(scene);
    if (lands.empty()) {
        stagekit::fail("add land first");
    }
    planting.most -= std::min(planting.most, planted(choice).size());
    const std::vector<stagekit::Placement> spots = plantSpots(scene, planting);
    if (spots.empty()) {
        stagekit::fail(
            "there is no room left for more, or the land is painted with something else");
    }
    if (const auto* piece = std::get_if<PiecePlant>(&choice)) {
        shelf_.place(piece->title, spots);
    } else {
        document_.insert(plantsAt(std::get<ReadyPlant>(choice), spots, lands.front()->file));
    }
}

void Landscaper::clear(const PlantChoice& choice) {
    if (const auto objects = planted(choice); !objects.empty()) {
        document_.remove(objects);
    }
}

}  // namespace stageforge
