#include "assets/land_model.hpp"

#include <algorithm>
#include <array>
#include <functional>
#include <utility>

#include "assets/land_file.hpp"
#include "stagekit/stage/mixed_ground.hpp"
#include "stagekit/stage/shapes.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

static_assert(kPaintNames.size() == stagekit::kMixedTextures);

constexpr std::array<unsigned, kPaintNames.size()> kGroundMaterials{4, 1, 2, 3, 13};
constexpr float kUnitsPerRepeat = 500;

const stagekit::Texture* findTexture(const stagekit::Model& model, std::string_view material) {
    const auto found = std::ranges::find(model.materials, material, &stagekit::Material::name);
    if (found == model.materials.end() || !found->textures[0]) {
        return nullptr;
    }
    return &model.textures.at(*found->textures[0]);
}

const stagekit::Texture& paintTexture(const stagekit::Scene& scene, std::string_view paint) {
    for (const stagekit::SceneObject& object : scene.objects) {
        if (const auto* texture = findTexture(object.model, paint)) {
            return *texture;
        }
    }
    stagekit::fail("{} has no material called {}", kPaintsFile, paint);
}

void addShares(stagekit::Model& model, const Land& land) {
    stagekit::Mesh& mesh = model.meshes.front();
    mesh.hasColors[1] = true;
    for (stagekit::Vertex& vertex : mesh.vertices) {
        vertex.colors[1] =
            stagekit::mixColor(land.nearest(vertex.position.x, vertex.position.z).shares);
    }
}

std::uint16_t mainPaint(const Land& land, const stagekit::Triangle& triangle) {
    PaintShares total{};
    for (const stagekit::Vec3& corner : triangle.corners) {
        const PaintShares& shares = land.nearest(corner.x, corner.z).shares;
        std::ranges::transform(total, shares, total.begin(), std::plus{});
    }
    return static_cast<std::uint16_t>(std::ranges::max_element(total) - total.begin());
}

stagekit::Collision solidLand(const Land& land, stagekit::Collision shape) {
    shape.surfaces.rows.clear();
    for (const unsigned material : kGroundMaterials) {
        shape.surfaces.rows.push_back(stagekit::Surface{}.withMaterial(material));
    }
    for (stagekit::Triangle& triangle : shape.triangles) {
        triangle.surface = mainPaint(land, triangle);
    }
    return shape;
}

}  // namespace

stagekit::Look readPaints(const std::filesystem::path& file) {
    const auto scene = stagekit::Scene::read(file, stagekit::Lighting::World);
    std::vector<stagekit::Texture> textures;
    for (const std::string_view paint : kPaintNames) {
        textures.push_back(paintTexture(scene, paint));
    }
    stagekit::Look out = stagekit::mixedLook(std::move(textures));
    out.unitsPerRepeat = kUnitsPerRepeat;
    return out;
}

CustomModel landModel(const Land& land, const stagekit::Look& paints, const std::string& model) {
    constexpr float kHalf = Land::kHalfSize;
    stagekit::Model mesh =
        stagekit::shapes::terrain(paints, {-kHalf, -kHalf, kHalf, kHalf}, Land::kSpacing,
                                  [&](float x, float z) { return land.nearest(x, z).height; });
    addShares(mesh, land);
    CustomModel out;
    out.data.key = modelKey(model);
    out.data.bodies.emplace_back().mesh.add(mesh, stagekit::Matrix{}, 0);
    out.data.bounds = mesh.bounds();
    out.shape = stagekit::shapes::toCollision(mesh);
    out.solid = solidLand(land, out.shape);
    out.scene = sceneOf(std::move(mesh));
    return out;
}

}  // namespace stageforge
