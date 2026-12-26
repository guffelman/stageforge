#pragma once

#include <map>
#include <memory>

#include "assets/model_preview.hpp"
#include "assets/room_mesh.hpp"
#include "assets/sky_models.hpp"
#include "stagekit/level/added_models.hpp"
#include "stagekit/level/custom_stage.hpp"

namespace stageforge {

struct StagePreview {
    ModelPreviews models;
    MeshData solid;
    std::shared_ptr<const SkyData> sky;
};

struct AddedPreview {
    ModelPreviews models;
    std::map<unsigned, MeshData> solids;
};

class StagePreviews {
public:
    [[nodiscard]] std::shared_ptr<const ModelPreview> model(
        const std::shared_ptr<const stagekit::level::CustomModel>& model) {
        return models_.load(model);
    }
    [[nodiscard]] StagePreview stage(const stagekit::level::CustomStage& stage);
    [[nodiscard]] AddedPreview added(const stagekit::level::AddedModels& added);

private:
    [[nodiscard]] ModelPreviews models(const stagekit::level::CustomModels& models);
    [[nodiscard]] std::shared_ptr<const SkyData> sky(
        const std::shared_ptr<const stagekit::level::SkyFiles>& files);

    PreviewCache models_;
    std::map<std::shared_ptr<const stagekit::level::SkyFiles>, std::shared_ptr<const SkyData>>
        skies_;
};

}  // namespace stageforge
