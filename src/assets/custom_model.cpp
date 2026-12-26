#include "assets/custom_model.hpp"

#include <algorithm>

#include "assets/land_file.hpp"
#include "assets/land_model.hpp"
#include "assets/piece_file.hpp"
#include "assets/room_model.hpp"
#include "stagekit/import/blender.hpp"
#include "stagekit/stage/flames.hpp"
#include "stagekit/stage/shapes.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

constexpr unsigned kWallWithoutClimbing = 2;

stagekit::Collision solidsOf(const stagekit::Scene& scene) {
    stagekit::Room room(0);
    scene.addTo(room);
    return room.collision();
}

stagekit::Collision withSurface(stagekit::Collision shape, const stagekit::Surface& surface) {
    shape.surfaces.rows.assign(shape.surfaces.rows.size(), surface);
    return shape;
}

CustomModel assemble(stagekit::Scene scene, stagekit::Collision solid, std::string key) {
    CustomModel out;
    out.scene = std::move(scene);
    out.solid = std::move(solid);
    out.data.key = std::move(key);
    ActorBody& body = out.data.bodies.emplace_back();
    for (stagekit::SceneObject& object : out.scene.objects) {
        if (object.drawn) {
            body.mesh.add(object.model, object.matrix, 0);
        }
        out.shape.append(stagekit::shapes::toCollision(object.model), object.matrix);
        object.solid = false;
    }
    for (const stagekit::Triangle& triangle : out.shape.triangles) {
        std::ranges::for_each(triangle.corners,
                              [&](const stagekit::Vec3& corner) { out.data.bounds.add(corner); });
    }
    return out;
}

CustomModel solidModel(stagekit::Scene scene, std::string key) {
    stagekit::Collision solid = solidsOf(scene);
    return assemble(std::move(scene), std::move(solid), std::move(key));
}

CustomModel readModel(const std::filesystem::path& file, const std::string& model) {
    if (file.extension() != kPieceExtension) {
        return solidModel(stagekit::Scene::read(file, stagekit::Lighting::World), modelKey(model));
    }
    PieceData piece = readPiece(stagekit::readFile(file));
    CustomModel out =
        assemble(sceneOf(std::move(piece.model)), std::move(piece.collision), modelKey(model));
    if (out.solid.triangles.empty()) {
        out.solid = out.shape;
    }
    return out;
}

}  // namespace

std::vector<stagekit::Lamp> lampsOf(const CustomModel& model, const Object& object) {
    std::vector<stagekit::Lamp> out = model.scene.lamps;
    for (stagekit::Lamp& lamp : out) {
        lamp = moved(lamp, object.placement().matrix());
        lamp.flame *= object.flame.size;
        lamp.flameHeight *= object.flame.height;
    }
    return out;
}

ActorData flameData() { return assemble(sceneOf(stagekit::stillFlame()), {}, kFlameKey).data; }

ActorData bakedData(std::vector<stagekit::RoomAssets> rooms) {
    ActorData out{.key = kBakedKey};
    MeshData& mesh = out.bodies.emplace_back().mesh;
    for (stagekit::RoomAssets& room : rooms) {
        for (auto& [name, model] : room.models) {
            std::erase_if(model.meshes, stagekit::isFlame);
            mesh.add(model, {}, 0);
        }
    }
    out.bounds = mesh.bounds;
    return out;
}

stagekit::Collision CustomModel::collision(ModelUse use) const {
    switch (use) {
        case ModelUse::Solid: return solid;
        case ModelUse::Shown:
        case ModelUse::Creature: return {};
        case ModelUse::Water: return withSurface(shape, stagekit::Surface{}.asWater());
        case ModelUse::Barrier:
            return withSurface(shape, stagekit::Surface{}
                                          .withWall(kWallWithoutClimbing)
                                          .withPass(stagekit::PassFlag::Camera));
    }
    return {};
}

stagekit::Scene sceneOf(stagekit::Model model) {
    stagekit::Scene out;
    stagekit::SceneObject& object = out.objects.emplace_back();
    object.model = std::move(model);
    object.solid = false;
    return out;
}

std::string modelKey(const std::string& model) { return std::string(kModelPrefix) + model; }

std::string modelKey(const Object& object) {
    std::string out = modelKey(object.model);
    if (object.plan) {
        out += "#" + std::to_string(object.plan->number);
    }
    return out;
}

std::shared_ptr<const CustomModel> ModelCache::load(const std::filesystem::path& folder,
                                                    const Object& object) {
    const std::scoped_lock lock(mutex_);
    if (object.plan) {
        return loadRoom(folder, object);
    }
    return object.land ? loadLand(folder, object) : loadFile(folder / object.model, object.model);
}

std::shared_ptr<const stagekit::Look> ModelCache::paints(const std::filesystem::path& file) {
    const auto changed = std::filesystem::last_write_time(file);
    if (paints_.file != file || paints_.changed != changed) {
        paints_ = {file, changed, std::make_shared<const stagekit::Look>(readPaints(file))};
    }
    return paints_.look;
}

std::shared_ptr<const CustomModel> ModelCache::loadRoom(const std::filesystem::path& folder,
                                                        const Object& object) {
    const std::filesystem::path looks = folder / object.model;
    const std::string key = modelKey(object);
    const auto changed = std::filesystem::last_write_time(stagekit::newestVersion(looks));
    RoomEntry& entry = rooms_[key];
    if (entry.model == nullptr || entry.changed != changed || entry.looks != looks ||
        entry.scale != object.scale || entry.plan != *object.plan) {
        entry = {changed, looks.string(), object.scale, *object.plan,
                 std::make_shared<const CustomModel>(solidModel(roomScene(looks, object), key))};
    }
    return entry.model;
}

std::shared_ptr<const CustomModel> ModelCache::loadLand(const std::filesystem::path& folder,
                                                        const Object& object) {
    const auto look = paints(folder / kPaintsFile);
    LandEntry& entry = lands_[object.model];
    if (entry.land != object.land || entry.paints != look) {
        entry = {object.land, look,
                 std::make_shared<const CustomModel>(landModel(*object.land, *look, object.model))};
    }
    return entry.model;
}

std::shared_ptr<const CustomModel> ModelCache::load(const std::filesystem::path& file,
                                                    const std::string& model) {
    const std::scoped_lock lock(mutex_);
    return loadFile(file, model);
}

std::shared_ptr<const CustomModel> ModelCache::loadFile(const std::filesystem::path& file,
                                                        const std::string& model) {
    const auto changed = std::filesystem::last_write_time(stagekit::newestVersion(file));
    Entry& entry = entries_[{file, model}];
    if (entry.model == nullptr || entry.changed != changed) {
        entry.model = std::make_shared<const CustomModel>(readModel(file, model));
        entry.changed = changed;
    }
    return entry.model;
}

}  // namespace stageforge
