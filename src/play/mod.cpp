#include "play/mod.hpp"

#include <algorithm>
#include <tuple>

#include "scene/scripts.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {

namespace fs = std::filesystem;

void readScripts(const fs::path& project, const Scene& scene, Mod& mod) {
    const auto read = [&](const std::string& name) {
        const fs::path file = scriptFile(project, name);
        if (!fs::is_regular_file(file)) {
            stagekit::fail("the script {} is missing", file.string());
        }
        mod.scripts[name] = stagekit::readText(file);
    };
    for (const auto& [id, object] : scene.objects()) {
        if (!object.script.empty()) {
            read(object.script);
            mod.scripted.push_back(object);
        }
    }
    std::ranges::stable_sort(mod.scripted, {}, [](const Object& object) {
        return std::tuple(object.file, object.tag, object.script, object.position.x,
                          object.position.y, object.position.z);
    });
    if (fs::is_regular_file(scriptFile(project, kStageScript))) {
        read(std::string(kStageScript));
    }
}

}  // namespace stageforge
