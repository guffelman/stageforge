#include "assets/stage_preview.hpp"

#include "assets/solid_mesh.hpp"

namespace stageforge {

ModelPreviews StagePreviews::models(const stagekit::level::CustomModels& models) {
    ModelPreviews out;
    for (const auto& [key, model] : models) {
        out[key] = models_.load(model);
    }
    return out;
}

std::shared_ptr<const SkyData> StagePreviews::sky(
    const std::shared_ptr<const stagekit::level::SkyFiles>& files) {
    if (files == nullptr) {
        return nullptr;
    }
    std::shared_ptr<const SkyData>& sky = skies_[files];
    if (sky == nullptr) {
        sky = std::make_shared<const SkyData>(readSky(stagekit::level::packSky(*files)));
    }
    return sky;
}

StagePreview StagePreviews::stage(const stagekit::level::CustomStage& stage) {
    return {models(stage.models), solidMesh(stage.stage.rooms().front()), sky(stage.sky)};
}

AddedPreview StagePreviews::added(const stagekit::level::AddedModels& added) {
    AddedPreview out{models(added.models), {}};
    for (const auto& [home, room] : added.rooms) {
        out.solids.emplace(home, solidMesh(room));
    }
    return out;
}

}  // namespace stageforge
