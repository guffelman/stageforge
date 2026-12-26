#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "assets/creature_files.hpp"
#include "assets/custom_model.hpp"
#include "assets/custom_sky.hpp"
#include "scene/scene.hpp"
#include "stagekit/stage/stage.hpp"
#include "stagekit/stage/water.hpp"
#include "utility/file_time.hpp"

namespace stageforge {

using FileTimes = std::map<std::filesystem::path, FileTime>;
using StageFiles = std::map<std::string, stagekit::Bytes>;

struct PlacedWater {
    stagekit::Vec3 position;
    stagekit::WaterDepth depth;
};

struct CustomStage {
    stagekit::Stage stage;
    std::map<std::string, std::shared_ptr<const CustomModel>> models;
    std::vector<std::string> problems;
    MeshData solid;
    std::shared_ptr<const CustomSky> sky;
    FileTimes times;
    std::vector<PlacedWater> waters;

    [[nodiscard]] const stagekit::Collision& collision() const;
};

struct StageCache {
    ModelCache models;
    SkyCache skies;
    CreatureCache creatures;
};

void placeModel(const CustomModel& model, const Object& object, stagekit::Room& room);
[[nodiscard]] FileTimes modelTimes(const std::filesystem::path& folder,
                                   const std::vector<Object>& objects);
enum class StageUse { Edit, Play };

[[nodiscard]] CustomStage buildStage(const std::filesystem::path& folder,
                                     const std::vector<Object>& objects, StageCache& cache,
                                     StageUse use = StageUse::Edit);
[[nodiscard]] Scene makeScene(const CustomStage& custom, const std::vector<Object>& objects);
[[nodiscard]] StageFiles exportFiles(const CustomStage& custom);
void setLayout(StageFiles& files, const Scene& scene);

}  // namespace stageforge
