#include "editor/plugin_uses.hpp"

#include <algorithm>
#include <ranges>

#include "courage/level/stage_edits.hpp"
#include "scene/level.hpp"
#include "stagekit/project/extensions.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

std::string userOf(Document& document, const std::string& plugin) {
    const std::string start = plugin + "/";
    const auto isFrom = [&](const std::string& script) { return script.starts_with(start); };
    for (const Object& object : std::views::values(document.scene().objects())) {
        if (isFrom(object.script)) {
            return "an actor in " + document.scene().stage();
        }
    }
    for (const auto& entry : fs::directory_iterator(document.project().root())) {
        const std::string stage = entry.path().filename().string();
        const fs::path edits = entry.path() / level::kStageEditsFile;
        if (stage != document.scene().stage() && fs::is_regular_file(edits) &&
            std::ranges::any_of(level::readScriptPlaces(edits), isFrom,
                                &stagekit::ScriptPlace::script)) {
            return "an actor in " + stage;
        }
    }
    for (const auto& item : document.items().held()) {
        if (isFrom(item.value("use", ""))) {
            return "the item " + item.value("name", "");
        }
    }
    for (const InstalledPlugin& other : document.plugins().list()) {
        if (std::ranges::count(other.about.needs, plugin, &stagekit::PluginNeed::name) > 0) {
            return "the plugin " + other.about.title;
        }
    }
    return {};
}

}  // namespace

void requireUnused(Document& document, const std::string& plugin) {
    if (document.files().extensions().feature(plugin)) {
        return;
    }
    if (const std::string user = userOf(document, plugin); !user.empty()) {
        stagekit::fail("{} still uses this plugin. Change that first, then remove it", user);
    }
}

}  // namespace stageforge
