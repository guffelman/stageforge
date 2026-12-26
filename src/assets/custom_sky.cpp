#include "assets/custom_sky.hpp"

#include <algorithm>

#include "scene/environment.hpp"
#include "scene/game_stage.hpp"
#include "stagekit/stage/plain_sky.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

using stagekit::Archive;
namespace fs = std::filesystem;

constexpr std::string_view kSkies = "sky";

Archive pack(const Archive::Folders& folders) {
    Archive out;
    for (const auto& [folder, files] : folders) {
        for (const auto& [name, data] : files) {
            out.add(folder, name, data);
        }
    }
    return out;
}

Archive::Folders readFiles(const fs::path& folder) {
    Archive::Folders out;
    for (const auto& entry : fs::recursive_directory_iterator(folder)) {
        const fs::path& file = entry.path();
        if (entry.is_regular_file() && !file.filename().string().starts_with('.')) {
            out[file.parent_path().filename().string()].emplace(file.filename().string(),
                                                                stagekit::readFile(file));
        }
    }
    return out;
}

unsigned roomWithSky(const Scene& scene) {
    const std::set<unsigned> outdoor = readEnvironment(scene, 0).outdoor;
    const auto found = std::ranges::find_if(scene.files(), [&](const LayoutFile& file) {
        return file.room && outdoor.contains(*file.room);
    });
    if (found == scene.files().end()) {
        stagekit::fail("{} is indoors and has no sky to take", scene.stage());
    }
    return *found->room;
}

}  // namespace

std::shared_ptr<const CustomSky> SkyCache::load(const fs::path& project, const std::string& name) {
    const std::scoped_lock lock(mutex_);
    const fs::path folder = name.empty() ? fs::path() : stagekit::safePath(project / kSkies, name);
    std::shared_ptr<const CustomSky>& sky = skies_[folder];
    if (sky == nullptr) {
        Archive::Folders files = name.empty() ? stagekit::plainSky() : readFiles(folder);
        SkyData data = readSky(pack(files));
        sky = std::make_shared<const CustomSky>(CustomSky{std::move(files), std::move(data)});
    }
    return sky;
}

StageLight takeSky(stagekit::GameData& game, const std::string& stage, const fs::path& project) {
    const unsigned room = roomWithSky(openStage(game.disc(), stage));
    const stagekit::Environment environment = game.environment(stage, room);
    if (!hasSky(pack(environment.files))) {
        stagekit::fail("{} shows no sky to take", stage);
    }
    const fs::path folder = stagekit::safePath(project / kSkies, stage);
    for (const auto& [group, files] : environment.files) {
        fs::create_directories(stagekit::safePath(folder, group));
        for (const auto& [name, data] : files) {
            stagekit::replaceFile(stagekit::safePath(folder / group, name), data);
        }
    }
    return {stagekit::readDaylight(environment), stage};
}

}  // namespace stageforge
