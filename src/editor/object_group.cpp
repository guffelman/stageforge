#include "editor/object_group.hpp"

#include <algorithm>
#include <string>

#include "assets/asset_copy.hpp"
#include "scene/level.hpp"
#include "stagekit/project/extensions.hpp"
#include "stagekit/project/scripts.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/project_paths.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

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
            const fs::path inProject = group.folder.filename() / object.model;
            object.model =
                shareModel(stagekit::safePath(group.folder.parent_path(),
                                              inProject.lexically_normal().generic_string()),
                           folder);
        }
    }
    group.folder = folder;
}

}  // namespace stageforge
