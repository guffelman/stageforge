#include "assets/room_model.hpp"

#include <algorithm>
#include <utility>

#include "scene/room_plan.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

struct Part {
    stagekit::Look look;
    stagekit::SurfaceName surface;
};

Part findPart(const stagekit::Scene& scene, std::string_view name) {
    for (const stagekit::SceneObject& object : scene.objects) {
        const auto& materials = object.model.materials;
        const auto found = std::ranges::find(materials, name, &stagekit::Material::name);
        if (found != materials.end()) {
            stagekit::Look look = stagekit::lookOf(object.model, name);
            look.unitsPerRepeat *= length(object.matrix.column(0));
            return {std::move(look),
                    object.surfaces.at(static_cast<std::size_t>(found - materials.begin()))};
        }
    }
    stagekit::fail("a room needs a material called {}", name);
}

void shrink(stagekit::Model& model, const stagekit::Vec3& scale) {
    for (stagekit::Mesh& mesh : model.meshes) {
        for (stagekit::Vertex& vertex : mesh.vertices) {
            vertex.position.x /= scale.x;
            vertex.position.y /= scale.y;
            vertex.position.z /= scale.z;
        }
    }
}

}  // namespace

stagekit::Scene roomScene(const std::filesystem::path& looks, const Object& room) {
    const auto source = stagekit::Scene::read(looks, stagekit::Lighting::World);
    Part floor = findPart(source, "Floor");
    Part wall = findPart(source, "Wall");
    Part ceiling = findPart(source, "Ceiling");
    const stagekit::shapes::RoomLooks parts{std::move(floor.look), std::move(wall.look),
                                            std::move(ceiling.look)};
    const auto build = [&](stagekit::shapes::RoomDetail detail) {
        stagekit::SceneObject object;
        object.name = room.name;
        object.surfaces = {floor.surface, wall.surface, ceiling.surface};
        object.model = stagekit::shapes::room(parts, roomSize(room), room.plan->doorways, detail);
        shrink(object.model, room.scale);
        object.drawn = detail == stagekit::shapes::RoomDetail::Shaded;
        object.solid = !object.drawn;
        return object;
    };
    stagekit::Scene out;
    out.objects = {build(stagekit::shapes::RoomDetail::Shaded),
                   build(stagekit::shapes::RoomDetail::Plain)};
    return out;
}

}  // namespace stageforge
