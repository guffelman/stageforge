#include "assets/plant_models.hpp"

#include <array>

#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using stagekit::Reader;

constexpr const char* kArchive = "/RELS.arc";
constexpr std::string_view kRel = "d_a_grass.rel";
constexpr std::size_t kRelSize = 57692;
constexpr std::uint8_t kStrip = 0x98;
constexpr std::size_t kIndices = 4;
constexpr std::uint8_t kRgb5a3 = 5;
constexpr std::uint8_t kCmpr = 14;

struct TextureData {
    std::size_t at;
    std::uint16_t width;
    std::uint16_t height;
    std::uint8_t format;
    std::array<std::uint8_t, 2> wrap;
    std::size_t size;
};

struct PlantModel {
    std::size_t commands;
    std::size_t commandSize;
    std::size_t positions;
    std::size_t normals;
    std::size_t colors;
    std::size_t uvs;
    TextureData texture;
    bool grass;
};

constexpr TextureData kBlade{0x7680, 32, 32, kRgb5a3, {1, 0}, 0x800};
constexpr TextureData kWaterGrass{0x7E80, 32, 32, kRgb5a3, {1, 0}, 0x800};
constexpr TextureData kPetals{0x9060, 64, 64, kCmpr, {2, 2}, 0x800};
constexpr TextureData kTallPetals{0xA0A0, 64, 128, kCmpr, {2, 2}, 0x1000};

// The plants have no files, their models are data inside the grass actor's program.
constexpr std::array<PlantModel, 4> kModels{{
    {0x8B00, 0xCB, 0x8680, 0x8A40, 0x8A4C, 0x8A60, kBlade, true},
    {0x8CC0, 0xD4, 0x8680, 0x8A40, 0x8A4C, 0x8A60, kWaterGrass, true},
    {0x9D20, 0x150, 0x9860, 0x9B24, 0x9BD8, 0x9BE0, kPetals, false},
    {0xB7C0, 0x138, 0xB0A0, 0xB568, 0xB688, 0xB690, kTallPetals, false},
}};

stagekit::Image decodeTexture(const Reader& in, const TextureData& data) {
    stagekit::Texture texture;
    texture.header[0] = data.format;
    texture.header[2] = static_cast<std::uint8_t>(data.width >> 8);
    texture.header[3] = static_cast<std::uint8_t>(data.width);
    texture.header[4] = static_cast<std::uint8_t>(data.height >> 8);
    texture.header[5] = static_cast<std::uint8_t>(data.height);
    const auto pixels = in.slice(data.at, data.size);
    texture.image.assign(pixels.begin(), pixels.end());
    return stagekit::Image::decode(texture);
}

MeshVertex vertexAt(const Reader& in, const PlantModel& model, std::size_t at) {
    const auto index = [&](std::size_t part) -> std::size_t {
        return in.at<std::uint8_t>(at + part);
    };
    MeshVertex out{};
    const auto [x, y, z] = in.vec3(model.positions + index(0) * 12);
    out.position = {x, y, z};
    out.normal = packNormal(in.vec3(model.normals + index(1) * 12));
    const std::size_t color = model.colors + index(2) * 4;
    out.colors[0] = {in.at<std::uint8_t>(color), in.at<std::uint8_t>(color + 1),
                     in.at<std::uint8_t>(color + 2), in.at<std::uint8_t>(color + 3)};
    const std::size_t uv = model.uvs + index(3) * 8;
    out.uvs[0] = {in.at<float>(uv), in.at<float>(uv + 4)};
    return out;
}

void readStrips(const Reader& in, const PlantModel& model, MeshData& out) {
    const std::size_t end = model.commands + model.commandSize;
    std::size_t at = model.commands;
    while (at < end && in.at<std::uint8_t>(at) == kStrip) {
        const std::size_t count = in.at<std::uint16_t>(at + 1);
        at += 3;
        for (std::size_t index = 2; index < count; ++index) {
            const std::size_t flip = index % 2;
            for (const std::size_t corner : {index - 2 + flip, index - 1 - flip, index}) {
                out.vertices.push_back(vertexAt(in, model, at + corner * kIndices));
                const auto& [x, y, z] = out.vertices.back().position;
                out.bounds.add({x, y, z});
            }
        }
        at += count * kIndices;
    }
}

VertexMaterial plantVertexMaterial() {
    constexpr std::uint32_t kLitByRoom = 1U | 2U | 0xFEU << 8 | 2U << 16 | 1U << 18;
    constexpr std::uint32_t kPlainColor = 2U;
    VertexMaterial out;
    out.texGenCount = 1;
    out.channels = {kLitByRoom, kPlainColor, kPlainColor, kPlainColor};
    out.texGens[0][0] = kPlainTexGen;
    return out;
}

constexpr std::uint32_t tevInputs(std::array<std::uint32_t, 4> color,
                                  std::array<std::uint32_t, 4> alpha) {
    return color[0] | color[1] << 4 | color[2] << 8 | color[3] << 12 | alpha[0] << 16 |
           alpha[1] << 19 | alpha[2] << 22 | alpha[3] << 25;
}

PixelMaterial plantPixelMaterial(bool grass) {
    constexpr std::uint32_t kClamped = 1U << 8;
    constexpr std::uint32_t kTimesFour = 2U << 6;
    constexpr std::uint32_t kLessHalf = 2U << 4;
    constexpr std::uint32_t kVertexColor = 4U << 16;
    PixelMaterial out;
    out.swaps.fill(kNoSwap);
    out.alphaTest = 6U | 3U << 3 | 0x80U << 8 | 0xFFU << 16;
    out.fog = 2;
    if (grass) {
        out.effect = Effect::Grass;
        out.stageCount = 2;
        out.stages[0] = {tevInputs({15, 10, 8, 15}, {7, 2, 5, 5}),
                         kClamped | (kClamped | kLessHalf) << 16, kVertexColor, 0};
        out.stages[1] = {tevInputs({15, 1, 4, 0}, {7, 7, 7, 4}),
                         kClamped | kTimesFour | kClamped << 16, kVertexColor, 0};
    } else {
        out.stageCount = 1;
        out.stages[0] = {tevInputs({15, 8, 10, 2}, {7, 7, 7, 4}),
                         kClamped | kTimesFour | kClamped << 16, kVertexColor, 0};
    }
    return out;
}

}  // namespace

ActorData loadPlant(stagekit::GameData& game, Plant plant) {
    const stagekit::Bytes& program = game.archive(kArchive).get(kRel);
    if (program.size() != kRelSize) {
        stagekit::fail("this disc's version of {} is not known, so plants are not drawn", kRel);
    }
    const Reader in(program);
    const PlantModel& model = kModels.at(static_cast<std::size_t>(plant));
    ActorBody body;
    readStrips(in, model, body.mesh);
    body.mesh.images.push_back(decodeTexture(in, model.texture));
    body.mesh.vertexMaterials.push_back(plantVertexMaterial());
    body.mesh.pixelMaterials.push_back(plantPixelMaterial(model.grass));
    Batch batch;
    batch.count = body.mesh.vertices.size();
    batch.textures[0] = {0, model.texture.wrap};
    body.mesh.batches.push_back(batch);
    ActorData out;
    out.key = plantKey(plant);
    out.plant = plant;
    out.bounds = body.mesh.bounds;
    out.bodies.push_back(std::move(body));
    return out;
}

}  // namespace stageforge
