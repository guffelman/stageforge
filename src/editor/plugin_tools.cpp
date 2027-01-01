#include "editor/plugin_tools.hpp"

#include <algorithm>
#include <memory>
#include <nlohmann/json.hpp>
#include <tuple>
#include <utility>

#include "assets/asset_copy.hpp"
#include "courage/level/light_json.hpp"
#include "courage/level/saved_object.hpp"
#include "courage/level/stage_light.hpp"
#include "scene/level.hpp"
#include "scene/room_plan.hpp"
#include "stagekit/framework/tool_script.hpp"
#include "stagekit/project/scripts.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_text.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

constexpr std::string_view kModels = "models";

json sceneToJson(const Scene& scene) {
    json objects = json::array();
    for (const auto& [id, object] : scene.objects()) {
        if (object.isFixed() || object.isStockProp() || object.isPathPoint() || object.onlyInGame) {
            continue;
        }
        Object shown = object;
        if (shown.plan) {
            shown.plan->doorways = doorwaysOf(object, scene);
        }
        json& out = objects.emplace_back(savedObject(shown));
        out["id"] = id;
    }
    return {{"stage", scene.stage()}, {"objects", std::move(objects)}};
}

json pluginNames(const std::vector<InstalledPlugin>& plugins) {
    json out = json::array();
    for (const InstalledPlugin& plugin : plugins) {
        out.push_back(plugin.about.name);
    }
    return out;
}

std::vector<Object> removedObjects(const json& answer, const Scene& scene) {
    std::vector<Object> out;
    for (const json& id : answer.value("removed", json::array())) {
        if (const Object* object = scene.find(id.get<ObjectId>())) {
            out.push_back(*object);
        }
    }
    return out;
}

}  // namespace

std::vector<PluginTool> PluginTools::list() const {
    std::vector<PluginTool> out;
    for (const InstalledPlugin& plugin : document_.plugins().list()) {
        const fs::path folder =
            document_.files().extensions().folder(plugin.about.name) / stagekit::kTools;
        if (!fs::is_directory(folder)) {
            continue;
        }
        for (const auto& entry : fs::directory_iterator(folder)) {
            if (entry.path().extension() == ".luau") {
                const auto info = stagekit::readScriptInfo(stagekit::readText(entry.path()));
                out.push_back({plugin.about.name, entry.path().stem().string(), info.properties});
            }
        }
    }
    std::ranges::sort(out, {},
                      [](const PluginTool& tool) { return std::tie(tool.plugin, tool.name); });
    return out;
}

Object PluginTools::readAnswer(const json& in, const std::string& tool) const {
    Object out = level::readSavedObject(in);
    out.file = document_.fileOf(0);
    const fs::path file = out.model;
    const bool isInFolder = file.has_parent_path();
    if (out.isModel() && (!isInFolder || in.contains("from"))) {
        const std::string plugin = in.value("from", tool);
        const fs::path root = document_.files().extensions().folder(plugin);
        const fs::path folder = isInFolder ? root : root / kModels;
        const fs::path name = isInFolder ? plugin / file.parent_path() / file.stem()
                                         : fs::path(plugin + "_" + file.stem().string());
        out.model = copyIn(document_.folder(), (kModels / name).generic_string(),
                           stagekit::safePath(folder, file.string()));
    }
    return out;
}

void PluginTools::run(const std::string& plugin, const std::string& tool, const json& values) {
    document_.requireCustom("a tool of a plugin");
    const Scene& scene = document_.scene();
    const fs::path folder = document_.files().extensions().folder(plugin);
    const fs::path script = stagekit::safePath(folder / stagekit::kTools, tool + ".luau");
    json shown = sceneToJson(scene);
    shown["plugins"] = pluginNames(document_.plugins().list());
    shown["items"] = document_.items().held();
    const json arguments = json::array({values, std::move(shown)});
    const json answer = stagekit::parseJson(
        stagekit::runTool(script, arguments.dump(), document_.files().extensions().reader()));

    std::vector<Object> objects;
    for (const json& object : answer.at("objects")) {
        objects.push_back(readAnswer(object, plugin));
    }
    std::vector<Object> removed = removedObjects(answer, scene);
    if (const Object* light = findLight(scene); light != nullptr && answer.contains("light")) {
        removed.push_back(*light);
        objects.push_back(newLight(level::readLight(answer.at("light"))));
    }
    selection_.clear();
    document_.exchange(removed, std::move(objects));
}

}  // namespace stageforge
