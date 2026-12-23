#include "assets/sky_models.hpp"

#include "stagekit/formats/layout.hpp"

namespace stageforge {
namespace {

constexpr std::string_view kDome = "vrbox_sora.bmd";
constexpr std::size_t kStageFlags = 0x0C;

MeshData skyMesh(const stagekit::Model& model) {
    MeshData out;
    out.add(model, {}, 0);
    for (Batch& batch : out.batches) {
        batch.translucent = false;
        batch.state.cull = 0;
        batch.state.depthTest = kDepthAlways;
        batch.state.writesDepth = false;
    }
    return out;
}

bool showsSun(const stagekit::Archive& archive) {
    const stagekit::Layout layout = stagekit::Layout::read(archive.get("stage.dzs"));
    const auto* settings = layout.find("STAG");
    return settings != nullptr &&
           (stagekit::Reader(settings->data).at<std::uint32_t>(kStageFlags) >> 20U & 0xFFU) != 0;
}

}  // namespace

bool hasSky(const stagekit::Archive& archive) { return archive.find(kDome) != nullptr; }

SkyData readSky(const stagekit::Archive& archive) {
    const auto part = [&](std::string_view file) {
        return skyMesh(stagekit::Model::read(archive.get(file)));
    };
    SkyData out{part(kDome), part("vrbox_kasumim.bmd"), part("vrbox_kumo.bmd"), std::nullopt};
    if (archive.find("vrbox_sun.bmd") != nullptr) {
        out.sun = part("vrbox_sun.bmd");
        out.sun->addUvAnimation(stagekit::TextureAnimation::read(archive.get("vrbox_sun.btk")), 0);
    }
    return out;
}

std::optional<SkyData> loadSky(stagekit::GameData& game, const std::string& stage) {
    const stagekit::Archive& archive = game.archive(stagekit::stageArchive(stage));
    if (!hasSky(archive)) {
        return std::nullopt;
    }
    SkyData out = readSky(archive);
    if (!showsSun(archive)) {
        out.sun.reset();
    }
    return out;
}

}  // namespace stageforge
