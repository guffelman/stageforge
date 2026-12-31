#include "assets/prop_mesh.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <optional>
#include <ranges>
#include <utility>
#include <vector>

#include "scene/place.hpp"
#include "stagekit/formats/plain_material.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr int kLargestPicture = 512;
constexpr float kUsualCut = 0.5F;
constexpr std::array<std::size_t, 3> kClockwise{0, 2, 1};
constexpr stagekit::Color kWhite{255, 255, 255, 255};

stagekit::Image fitted(const stagekit::Image& image) {
    const int largest = std::max(image.width, image.height);
    if (largest <= kLargestPicture) {
        return image;
    }
    const auto fit = [&](int size) { return std::max(1, size * kLargestPicture / largest); };
    return image.scaled(fit(image.width), fit(image.height));
}

stagekit::Color tinted(const stagekit::Color& color, const std::array<float, 4>& tint) {
    stagekit::Color out;
    for (std::size_t channel = 0; channel < out.size(); ++channel) {
        const float value = static_cast<float>(color[channel]) * tint[channel];
        out[channel] = static_cast<std::uint8_t>(std::clamp(value, 0.0F, 255.0F));
    }
    return out;
}

Vec3 faceNormal(const std::array<Vec3, 3>& corners) {
    return stagekit::normalized(stagekit::cross(corners[1] - corners[0], corners[2] - corners[0]));
}

struct Look {
    stagekit::AlphaMode alpha = stagekit::AlphaMode::Opaque;
    bool bothSides = false;
    std::optional<std::size_t> picture;
    std::array<float, 3> glow{};
    std::optional<std::size_t> glowPicture;
    auto operator<=>(const Look&) const = default;
};

class PropMesh {
public:
    PropMesh(const stagekit::ModelAsset& model, ActorData& out)
        : model_(model), mesh_(out.bodies.emplace_back().mesh), bounds_(out.bounds) {}

    void add(const stagekit::AssetPart& part) {
        for (const stagekit::AssetMesh& mesh : part.meshes) {
            add(mesh, part);
        }
    }
    void finish() {
        for (auto& [batch, triangles] : std::views::values(looks_)) {
            batch.first = mesh_.triangles.size();
            batch.count = triangles.size();
            mesh_.triangles.insert(mesh_.triangles.end(), triangles.begin(), triangles.end());
            mesh_.batches.push_back(std::move(batch));
        }
    }
    [[nodiscard]] std::shared_ptr<const stagekit::Collision> takeShape() {
        return std::make_shared<const stagekit::Collision>(std::move(shape_));
    }

private:
    struct Drawn {
        Batch batch;
        std::vector<std::uint32_t> triangles;
    };

    Drawn& drawn(const stagekit::AssetMaterial& material) {
        const auto [found, isNew] =
            looks_.try_emplace({material.alpha, material.bothSides, material.colorPicture,
                                material.glow, material.glowPicture});
        if (isNew) {
            found->second.batch = addMaterial(material);
        }
        return found->second;
    }

    Batch addMaterial(const stagekit::AssetMaterial& material) {
        const stagekit::Material plain =
            stagekit::plainMaterial(material.name, {.alphaMode = material.alpha,
                                                    .lighting = stagekit::Lighting::World,
                                                    .doubleSided = material.bothSides});
        mesh_.vertexMaterials.push_back(vertexMaterial(plain));
        mesh_.pixelMaterials.push_back(pixelMaterial(plain));
        mesh_.materials.push_back(material.name);
        Batch batch{.material = mesh_.materials.size() - 1,
                    .state = renderState(plain),
                    .translucent = stagekit::isTranslucent(plain),
                    .glow = material.glow,
                    .cut = material.alpha == stagekit::AlphaMode::Mask ? kUsualCut : 0};
        if (material.colorPicture) {
            batch.textures[0].image = picture(*material.colorPicture);
        }
        if (material.glowPicture) {
            batch.textures[1].image = picture(*material.glowPicture);
        }
        return batch;
    }

    std::size_t picture(std::size_t index) {
        const auto [found, isNew] = pictures_.emplace(index, mesh_.images.size());
        if (isNew) {
            mesh_.images.push_back(fitted(model_.pictures.at(index).image));
        }
        return found->second;
    }

    void add(const stagekit::AssetMesh& mesh, const stagekit::AssetPart& part) {
        const stagekit::AssetMaterial& material = model_.materials.at(mesh.material);
        std::vector<std::uint32_t>& triangles = drawn(material).triangles;
        const auto vertex = [&](std::size_t from, const Vec3& normal) {
            addVertex(mesh, mesh.vertices.at(from), part.place, normal, material.color);
        };
        const std::size_t shared = mesh_.vertices.size();
        for (std::size_t from = 0; mesh.hasNormals && from < mesh.vertices.size(); ++from) {
            vertex(from, part.place.normal(mesh.vertices[from].normal));
        }
        for (std::size_t first = 0; first + 2 < mesh.triangles.size(); first += 3) {
            stagekit::Triangle& triangle = shape_.triangles.emplace_back();
            for (std::size_t corner = 0; corner < 3; ++corner) {
                const Vec3& at = mesh.vertices.at(mesh.triangles[first + corner]).position;
                triangle.corners[corner] = part.place.point(at) * kUnitsPerMeter;
                bounds_.add(triangle.corners[corner]);
            }
            for (const std::size_t corner : kClockwise) {
                const std::size_t from = mesh.triangles[first + corner];
                if (!mesh.hasNormals) {
                    vertex(from, faceNormal(triangle.corners));
                }
                triangles.push_back(static_cast<std::uint32_t>(
                    mesh.hasNormals ? shared + from : mesh_.vertices.size() - 1));
            }
        }
    }

    void addVertex(const stagekit::AssetMesh& mesh, const stagekit::Vertex& from,
                   const stagekit::Matrix& place, const Vec3& normal,
                   const std::array<float, 4>& tint) {
        const Vec3 at = place.point(from.position) * kUnitsPerMeter;
        mesh_.vertices.push_back(
            {.position = {at.x, at.y, at.z},
             .normal = packNormal(stagekit::normalized(normal)),
             .uvs = {from.uvs[0], from.uvs[1], from.uvs[2], from.uvs[3]},
             .colors = {tinted(mesh.hasColors ? from.colors[0] : kWhite, tint), kWhite}});
    }

    const stagekit::ModelAsset& model_;
    MeshData& mesh_;
    stagekit::Bounds& bounds_;
    std::map<Look, Drawn> looks_;
    std::map<std::size_t, std::size_t> pictures_;
    stagekit::Collision shape_;
};

}  // namespace

ActorData propData(std::string key, const stagekit::ModelAsset& model) {
    ActorData out{.key = std::move(key)};
    PropMesh mesh(model, out);
    int finest = std::numeric_limits<int>::max();
    for (const stagekit::AssetPart& part : model.parts) {
        if (part.drawn) {
            finest = std::min(finest, part.level);
        }
    }
    for (const stagekit::AssetPart& part : model.parts) {
        if (part.drawn && part.level == finest) {
            mesh.add(part);
        }
    }
    mesh.finish();
    out.shape = mesh.takeShape();
    return out;
}

}  // namespace stageforge
