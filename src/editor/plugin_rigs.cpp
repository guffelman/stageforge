#include "editor/plugin_rigs.hpp"

#include <format>

#include "courage/mod/creatures.hpp"
#include "stagekit/project/scripts.hpp"

namespace stageforge {

namespace fs = std::filesystem;

void addPluginRigs(const fs::path& folder, const std::string& plugin, level::CreatureCache& cache,
                   stagekit::Mod& mod) {
    if (!fs::is_directory(folder / stagekit::kRigs)) {
        return;
    }
    for (const auto& entry : fs::directory_iterator(folder / stagekit::kRigs)) {
        const std::string model =
            (fs::path(stagekit::kRigs) / entry.path().filename()).generic_string();
        const std::string name = std::format("{}/{}", plugin, entry.path().stem().string());
        mod.rigs[name] = stagekit::creatureArchive(folder, model);
        mod.overrides.merge(cache.load(folder, model));
    }
}

}  // namespace stageforge
