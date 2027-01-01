#include "assets/room_mesh.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <ranges>
#include <span>

#include "assets/solid_mesh.hpp"
#include "courage/stage/hidden_faces.hpp"
#include "scene/wind.hpp"
#include "stagekit/formats/material_effect.hpp"

namespace stageforge {
namespace {

using stagekit::Material;
using stagekit::Vec3;

constexpr unsigned kDistortion = 2;
constexpr unsigned kReflection = 10;
constexpr std::array<unsigned, 3> kDrawnLate{3, 9, 17};

MeshVertex convert(const stagekit::Mesh& mesh, std::size_t index, const stagekit::Matrix& place) {
    const stagekit::Vertex& vertex = mesh.vertices[index];
    const Vec3 position = place.point(vertex.position);
    const Vec3 normal =
        mesh.hasNormals ? stagekit::normalized(place.normal(vertex.normal)) : Vec3{};
    MeshVertex out{};
    out.position = {position.x, position.y, position.z};
    out.normal = packNormal(normal);
    out.uvs = {vertex.uvs[0], vertex.uvs[1], vertex.uvs[2], vertex.uvs[3]};
    if (index < mesh.matrixIndices.size()) {
        out.bone = mesh.matrixIndices[index];
    }
    for (std::size_t set = 0; set < out.colors.size(); ++set) {
        out.colors[set] =
            mesh.hasColors[set] ? vertex.colors[set] : stagekit::Color{255, 255, 255, 255};
    }
    return out;
}

bool needsScreen(const Material& material) {
    const auto effect = effectNumber(material);
    return effect == kDistortion || effect == kReflection;
}

bool isDrawnLate(const Material& material) {
    const auto effect = effectNumber(material);
    return effect && std::ranges::find(kDrawnLate, *effect) != kDrawnLate.end();
}

void setTurns(std::span<Batch> batches) {
    std::vector<Batch*> entered;
    for (Batch& batch : std::views::reverse(batches)) {
        entered.push_back(&batch);
    }
    std::ranges::stable_sort(entered, {}, &Batch::joint);
    for (std::size_t turn = 0; turn < entered.size(); ++turn) {
        entered[turn]->turn += turn;
    }
}

std::uint8_t ambientIndex(std::string_view file) {
    constexpr std::array<std::uint8_t, 6> kAmbient{0, 1, 2, 3, 3, 0};
    if (!file.starts_with("model") || file.size() < 6 || file[5] < '0' || file[5] > '5') {
        return 0;
    }
    return kAmbient[static_cast<std::size_t>(file[5] - '0')];
}

bool hasCloudShadow(const Material& material, const VertexMaterial& vertexMaterial) {
    const auto effect = effectNumber(material);
    return (effect == 0U || effect == 1U || effect == 16U) &&
           vertexMaterial.projections[0][kCloudShadowMatrix] == kWorldProjection;
}

void addMaterials(const std::vector<Material>& materials, MeshData& out) {
    for (const Material& material : materials) {
        out.vertexMaterials.push_back(vertexMaterial(material));
        if (hasCloudShadow(material, out.vertexMaterials.back())) {
            out.clouds.push_back(out.vertexMaterials.size() - 1);
        }
        out.pixelMaterials.push_back(pixelMaterial(material));
        out.materials.push_back(material.name);
    }
}

void addMoves(const std::vector<Material>& materials, std::size_t firstMaterial, MeshData& out) {
    for (std::size_t index = 0; index < materials.size(); ++index) {
        const Material& material = materials[index];
        for (const stagekit::PictureMove& move : material.moves) {
            out.uvAnimations.push_back(
                {move.playback(), {move.target(material.name)}, {firstMaterial + index}});
        }
    }
}

Batch makeBatch(const stagekit::Model& model, const stagekit::Mesh& mesh, std::size_t firstImage) {
    const Material& material = model.materials.at(mesh.material);
    Batch out{.count = mesh.vertices.size(),
              .joint = mesh.joint,
              .isDrawnLate = isDrawnLate(material),
              .state = renderState(material),
              .translucent = isTranslucent(material),
              .effect = shownEffect(model, mesh)};
    for (std::size_t slot = 0; slot < out.textures.size(); ++slot) {
        if (const auto texture = material.textures[slot]) {
            const auto& header = model.textures.at(*texture).header;
            out.textures[slot] = {firstImage + *texture, {header[6], header[7]}};
        }
    }
    return out;
}

}  // namespace

std::array<std::int8_t, 4> packNormal(const Vec3& normal) {
    const auto pack = [](float value) {
        return static_cast<std::int8_t>(std::lround(std::clamp(value, -1.0F, 1.0F) * 127));
    };
    return {pack(normal.x), pack(normal.y), pack(normal.z), 0};
}

void MeshData::add(const stagekit::Model& model, const stagekit::Matrix& place,
                   std::uint8_t ambient) {
    const std::size_t firstImage = images.size();
    const std::size_t firstMaterial = materials.size();
    for (const stagekit::Texture& texture : model.textures) {
        images.push_back(texture.external() ? stagekit::Image(1, 1, {128, 128, 128, 255})
                                            : stagekit::Image::decode(texture));
        imageKeys.push_back(stagekit::keyOf(texture));
    }
    addMaterials(model.materials, *this);
    addMoves(model.materials, firstMaterial, *this);
    std::size_t count = vertices.size();
    for (const stagekit::Mesh& mesh : model.meshes) {
        count += mesh.vertices.size();
    }
    vertices.reserve(count);
    const std::size_t firstBatch = batches.size();
    for (const stagekit::Mesh& mesh : model.meshes) {
        if (needsScreen(model.materials.at(mesh.material))) {
            continue;
        }
        Batch& batch = batches.emplace_back(makeBatch(model, mesh, firstImage));
        batch.first = vertices.size();
        batch.material = firstMaterial + mesh.material;
        batch.shape = mesh.shape;
        batch.ambient = ambient;
        batch.turn = firstBatch;
        for (std::size_t index = 0; index < mesh.vertices.size(); ++index) {
            const auto& [x, y, z] = vertices.emplace_back(convert(mesh, index, place)).position;
            bounds.add({x, y, z});
        }
    }
    setTurns(std::span(batches).subspan(firstBatch));
}

void MeshData::addUvAnimation(const stagekit::TextureAnimation& animation,
                              std::size_t firstMaterial) {
    UvAnimation out{animation.playback, {}, {}};
    for (const auto& target : animation.targets) {
        const auto found = std::find(materials.begin() + static_cast<std::ptrdiff_t>(firstMaterial),
                                     materials.end(), target.material);
        if (found != materials.end()) {
            out.targets.push_back(target);
            out.materials.push_back(static_cast<std::size_t>(found - materials.begin()));
        }
    }
    if (!out.targets.empty()) {
        uvAnimations.push_back(std::move(out));
    }
}

void MeshData::addRoomMoves(const stagekit::RoomAssets& room, const std::string& model,
                            std::size_t firstMaterial) {
    const auto found = room.animations.find(model.substr(0, model.rfind('.')) + ".btk");
    if (found != room.animations.end()) {
        addUvAnimation(stagekit::TextureAnimation::read(found->second), firstMaterial);
    }
}

MeshData cube() {
    constexpr std::array<std::array<float, 2>, 6> kCorners{
        {{-1, -1}, {1, -1}, {1, 1}, {-1, -1}, {1, 1}, {-1, 1}}};
    const auto channel = [](float value) { return static_cast<std::uint8_t>(value > 0 ? 255 : 0); };
    MeshData out;
    for (std::size_t axis = 0; axis < 3; ++axis) {
        for (const float side : {-1.0F, 1.0F}) {
            for (const auto& [u, v] : kCorners) {
                MeshVertex vertex{};
                vertex.position[axis] = side;
                vertex.position[(axis + 1) % 3] = u * side;
                vertex.position[(axis + 2) % 3] = v;
                vertex.normal[axis] = side > 0 ? 127 : -127;
                vertex.colors = {stagekit::Color{255, 255, 255, 255},
                                 stagekit::Color{channel(u), channel(v), 0, 255}};
                out.vertices.push_back(vertex);
            }
        }
    }
    VertexMaterial& material = out.vertexMaterials.emplace_back();
    material.matColor.fill({1, 1, 1, 1});
    constexpr std::uint32_t kLit = 1U | 2U | 4U << 8 | 2U << 16;
    constexpr std::uint32_t kPlainColor = 2U;
    material.channels = {kLit, kLit, kPlainColor, kPlainColor};
    out.pixelMaterials.emplace_back();
    out.batches.push_back({.count = out.vertices.size(), .ambient = kActorAmbient});
    return out;
}

RoomData loadRoom(stagekit::GameData& game, const std::string& stage, unsigned room,
                  const stagekit::Placement& place) {
    RoomData out = makeRoom(game.room(stage, room), room, place);
    const auto& archive = game.archive(std::format("/res/Stage/{}/R{:02}_00.arc", stage, room));
    out.mesh.cloudDrift = Wind::of(stagekit::Layout::read(archive.get("room.dzr"))).cloudDrift();
    return out;
}

RoomData makeRoom(const stagekit::RoomAssets& assets, unsigned room,
                  const stagekit::Placement& place) {
    const stagekit::Matrix matrix = place.matrix();
    RoomData out;
    out.room = room;
    std::vector<const stagekit::Model*> drawn;
    for (const auto& [name, model] : assets.models) {
        drawn.push_back(&model);
        const std::size_t first = out.mesh.materials.size();
        out.mesh.add(model, matrix, ambientIndex(name));
        out.mesh.addRoomMoves(assets, name, first);
    }
    out.collision = assets.collision;
    for (stagekit::Triangle& triangle : out.collision.triangles) {
        for (Vec3& corner : triangle.corners) {
            corner = matrix.point(corner);
        }
    }
    out.solid = solidMesh(out.collision, stagekit::findHiddenFaces(assets.collision, drawn));
    return out;
}

}  // namespace stageforge
