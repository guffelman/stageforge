#include "assets/custom_model.hpp"

#include <algorithm>

#include "assets/land_file.hpp"
#include "assets/land_model.hpp"
#include "assets/piece_file.hpp"
#include "stagekit/import/blender.hpp"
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

CustomModel readModel(const std::filesystem::path& file, const std::string& model) {
    CustomModel out;
    if (file.extension() == kPieceExtension) {
        PieceData piece = readPiece(stagekit::readFile(file));
        out.scene = sceneOf(std::move(piece.model));
        out.solid = std::move(piece.collision);
    } else {
        out.scene = stagekit::Scene::read(file, stagekit::Lighting::World);
        out.solid = solidsOf(out.scene);
    }
    out.data.key = modelKey(model);
    ActorBody& body = out.data.bodies.emplace_back();
    for (stagekit::SceneObject& object : out.scene.objects) {
        if (object.drawn) {
            body.mesh.add(object.model, object.matrix, 0);
        }
        out.shape.append(stagekit::shapes::toCollision(object.model), object.matrix);
        object.solid = false;
    }
    if (out.solid.triangles.empty()) {
        out.solid = out.shape;
    }
    for (const stagekit::Triangle& triangle : out.shape.triangles) {
        std::ranges::for_each(triangle.corners,
                              [&](const stagekit::Vec3& corner) { out.data.bounds.add(corner); });
    }
    return out;
}

}  // namespace

stagekit::Collision CustomModel::collision(ModelUse use) const {
    switch (use) {
        case ModelUse::Solid: return solid;
        case ModelUse::Shown: return {};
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

std::shared_ptr<const CustomModel> ModelCache::load(const std::filesystem::path& folder,
                                                    const Object& object) {
    return object.land ? loadLand(folder, object) : load(folder / object.model, object.model);
}

std::shared_ptr<const stagekit::Look> ModelCache::paints(const std::filesystem::path& file) {
    const auto changed = std::filesystem::last_write_time(file);
    if (paints_.file != file || paints_.changed != changed) {
        paints_ = {file, changed, std::make_shared<const stagekit::Look>(readPaints(file))};
    }
    return paints_.look;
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
    const auto changed = std::filesystem::last_write_time(stagekit::newestVersion(file));
    Entry& entry = entries_[{file, model}];
    if (entry.model == nullptr || entry.changed != changed) {
        entry.model = std::make_shared<const CustomModel>(readModel(file, model));
        entry.changed = changed;
    }
    return entry.model;
}

}  // namespace stageforge
