#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "assets/custom_model.hpp"
#include "assets/own_sky.hpp"
#include "scene/scene.hpp"
#include "stagekit/stage/stage.hpp"
#include "utility/file_time.hpp"

namespace stageforge {

using FileTimes = std::map<std::filesystem::path, FileTime>;

struct CustomStage {
    stagekit::Stage stage;
    std::map<std::string, std::shared_ptr<const CustomModel>> models;
    std::vector<std::string> problems;
    MeshData solid;
    std::shared_ptr<const OwnSky> sky;
    FileTimes times;

    [[nodiscard]] const stagekit::Collision& collision() const;
};

struct StageCache {
    ModelCache models;
    SkyCache skies;
};

[[nodiscard]] bool isCustomStage(const std::filesystem::path& folder);
[[nodiscard]] std::vector<std::string> customStages(const std::filesystem::path& projects);
void createStage(const std::filesystem::path& folder, const std::filesystem::path& paints,
                 const StageLight& light);
[[nodiscard]] std::vector<Object> readOwnObjects(const std::filesystem::path& folder);
void writeOwnObjects(const std::filesystem::path& folder, const std::vector<Object>& objects);
[[nodiscard]] FileTimes modelTimes(const std::filesystem::path& folder,
                                   const std::vector<Object>& objects);
[[nodiscard]] CustomStage buildStage(const std::filesystem::path& folder,
                                     const std::vector<Object>& objects, StageCache& cache);
[[nodiscard]] Scene makeScene(const CustomStage& custom, const std::vector<Object>& objects);
[[nodiscard]] std::map<std::string, stagekit::Bytes> exportFiles(const CustomStage& custom,
                                                                 const Scene& scene);

}  // namespace stageforge
