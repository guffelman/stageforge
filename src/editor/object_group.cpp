#include "editor/object_group.hpp"

#include <algorithm>
#include <format>
#include <string>

#include "editor/asset_copy.hpp"
#include "scene/level.hpp"
#include "stagekit/project/extensions.hpp"
#include "stagekit/project/scripts.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

std::string shareModel(const fs::path& file, const fs::path& folder) {
    const stagekit::Bytes data = stagekit::readFile(file);
    const std::string title = file.stem().string();
    const auto taken = [&](const std::string& name) {
        const fs::path target = folder / "models" / name / file.filename();
        return fs::exists(target.parent_path()) &&
               !(fs::exists(target) && stagekit::readFile(target) == data);
    };
    std::string name = title;
    for (int number = 2; taken(name); ++number) {
        name = std::format("{}_{}", title, number);
    }
    return copyIn(folder, std::format("models/{}/{}", name, title), file);
}

void dropOuterLinks(std::vector<Object>& objects) {
    for (Object& object : objects) {
        std::erase_if(object.scriptLinks, [&](const ScriptLink& link) {
            return std::ranges::find(objects, link.target, &Object::id) == objects.end();
        });
    }
}

}  // namespace

void moveInto(ObjectGroup& group, const fs::path& folder) {
    if (group.folder == folder) {
        return;
    }
    dropOuterLinks(group.objects);
    for (Object& object : group.objects) {
        if (!object.script.empty() && !stagekit::isFromPlugin(object.script)) {
            const std::string text =
                stagekit::readText(stagekit::scriptFile(group.folder, object.script));
            object.script = stagekit::shareScript(folder, object.script, text);
        }
        if (object.isModel() && !object.land && fs::path(object.model).is_relative()) {
            object.model = shareModel(stagekit::safePath(group.folder, object.model), folder);
        }
    }
    group.folder = folder;
}

}  // namespace stageforge
