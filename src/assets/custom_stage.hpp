#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "assets/custom_model.hpp"
#include "scene/scene.hpp"
#include "stagekit/stage/stage.hpp"

namespace stageforge {

struct CustomStage {
    stagekit::Stage stage;
    std::map<std::string, std::shared_ptr<const CustomModel>> models;
    std::vector<std::string> problems;
    MeshData solid;

    [[nodiscard]] const stagekit::Collision& collision() const;
};

[[nodiscard]] bool isCustomStage(const std::filesystem::path& folder);
[[nodiscard]] std::vector<std::string> customStages(const std::filesystem::path& projects);
void createStage(const std::filesystem::path& folder, const std::filesystem::path& paints);
[[nodiscard]] std::vector<Object> readModels(const std::filesystem::path& folder);
void writeModels(const std::filesystem::path& folder, const std::vector<Object>& models);
[[nodiscard]] CustomStage buildStage(const std::filesystem::path& folder,
                                     const std::vector<Object>& models, ModelCache& cache);
[[nodiscard]] Scene makeScene(const CustomStage& custom, const std::vector<Object>& models);
[[nodiscard]] std::map<std::string, stagekit::Bytes> exportFiles(const CustomStage& custom,
                                                                 const Scene& scene);

}  // namespace stageforge
