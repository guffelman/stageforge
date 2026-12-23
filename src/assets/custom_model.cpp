#include "assets/custom_model.hpp"

#include "assets/piece_file.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

void addTriangles(const stagekit::SceneObject& object, CustomModel& out) {
    out.collision.surfaces.rows.resize(1);
    for (const stagekit::Mesh& mesh : object.model.meshes) {
        for (std::size_t at = 0; at + 2 < mesh.vertices.size(); at += 3) {
            stagekit::Triangle& triangle = out.collision.triangles.emplace_back();
            for (std::size_t corner = 0; corner < 3; ++corner) {
                const stagekit::Vec3 point =
                    object.matrix.point(mesh.vertices[at + corner].position);
                triangle.corners[corner] = point;
                out.data.bounds.add(point);
            }
        }
    }
}

stagekit::Scene sceneOf(const stagekit::Model& model) {
    stagekit::SceneObject object;
    object.name = "piece";
    object.model = model;
    object.solid = false;
    stagekit::Scene out;
    out.objects.push_back(std::move(object));
    return out;
}

CustomModel readModel(const std::filesystem::path& file, const std::string& model) {
    CustomModel out;
    if (file.extension() == kPieceExtension) {
        PieceData piece = readPiece(stagekit::readFile(file));
        out.scene = sceneOf(piece.model);
        out.solid = std::move(piece.collision);
    } else {
        out.scene = stagekit::Scene::read(file, stagekit::Lighting::World);
    }
    out.data.key = modelKey(model);
    ActorBody& body = out.data.bodies.emplace_back();
    for (const stagekit::SceneObject& object : out.scene.objects) {
        if (object.drawn) {
            body.mesh.add(object.model, object.matrix, 0);
        }
        addTriangles(object, out);
    }
    return out;
}

}  // namespace

std::string modelKey(const std::string& model) { return std::string(kModelPrefix) + model; }

std::shared_ptr<const CustomModel> ModelCache::load(const std::filesystem::path& file,
                                                    const std::string& model) {
    const auto changed = std::filesystem::last_write_time(file);
    Entry& entry = entries_[{file, model}];
    if (entry.model == nullptr || entry.changed != changed) {
        entry.model = std::make_shared<const CustomModel>(readModel(file, model));
        entry.changed = changed;
    }
    return entry.model;
}

}  // namespace stageforge
