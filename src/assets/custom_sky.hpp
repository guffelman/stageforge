#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <mutex>
#include <string>

#include "assets/sky_models.hpp"
#include "scene/stage_light.hpp"
#include "stagekit/formats/archive.hpp"

namespace stageforge {

struct CustomSky {
    stagekit::Archive::Folders files;
    SkyData data;
};

class SkyCache {
public:
    [[nodiscard]] std::shared_ptr<const CustomSky> load(const std::filesystem::path& project,
                                                        const std::string& name);

private:
    std::mutex mutex_;
    std::map<std::filesystem::path, std::shared_ptr<const CustomSky>> skies_;
};

[[nodiscard]] StageLight takeSky(stagekit::GameData& game, const std::string& stage,
                                 const std::filesystem::path& project);

}  // namespace stageforge
