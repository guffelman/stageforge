#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <string>

#include "assets/sky_models.hpp"
#include "scene/stage_light.hpp"
#include "stagekit/formats/archive.hpp"

namespace stageforge {

struct OwnSky {
    stagekit::Archive::Folders files;
    SkyData data;
};

class SkyCache {
public:
    [[nodiscard]] std::shared_ptr<const OwnSky> load(const std::filesystem::path& project,
                                                     const std::string& name);

private:
    std::map<std::filesystem::path, std::shared_ptr<const OwnSky>> skies_;
};

[[nodiscard]] StageLight takeSky(stagekit::GameData& game, const std::string& stage,
                                 const std::filesystem::path& project);

}  // namespace stageforge
