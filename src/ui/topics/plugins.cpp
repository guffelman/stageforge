#include <tuple>

#include "editor/plugin_uses.hpp"
#include "stagekit/framework/option_json.hpp"
#include "ui/topics/topics.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

const FileChoice kPlugin{"plugin", FileChoice::Dialog::OpenFolder};

json toolsToJson(const PluginTools& tools) {
    json out = json::array();
    for (const auto& [plugin, name, properties] : tools.list()) {
        out.push_back(
            {{"plugin", plugin}, {"name", name}, {"properties", propertiesToJson(properties)}});
    }
    return out;
}

json pluginsMessage(const Plugins& plugins, const PluginTools& tools) {
    json about = json::array();
    for (const auto& [plugin, problem, isBuiltIn, isOutdated, isFromGit] : plugins.list()) {
        about.push_back({{"name", plugin.name},
                         {"title", plugin.title},
                         {"about", plugin.about},
                         {"version", plugin.version},
                         {"author", plugin.author},
                         {"problem", problem},
                         {"builtIn", isBuiltIn},
                         {"outdated", isOutdated},
                         {"fromGit", isFromGit}});
    }
    return {{"type", "plugins"},
            {"plugins", plugins.entries()},
            {"about", std::move(about)},
            {"tools", toolsToJson(tools)}};
}

}  // namespace

void addPlugins(const UiPorts& ui, Editor& editor) {
    Plugins& plugins = editor.document().plugins();
    ui.commands.add("addPlugin", [&](const json&) {
        ui.picker.pick(kPlugin,
                       [&](const std::filesystem::path& folder) { plugins.install(folder); });
    });
    ui.commands.add("downloadPlugin",
                    [&](const json& in) { plugins.download(in.at("address").get<std::string>()); });
    ui.commands.add("removePlugin", [&](const json& in) {
        const auto name = in.at("name").get<std::string>();
        requireUnused(editor.document(), name);
        plugins.remove(name);
    });
    ui.commands.add("updatePlugin",
                    [&](const json& in) { plugins.update(in.at("name").get<std::string>()); });
    ui.commands.add("copyFeature",
                    [&](const json& in) { plugins.copyFeature(in.at("name").get<std::string>()); });
    ui.commands.add("runPluginTool", [&](const json& in) {
        editor.pluginTools().run(in.at("plugin").get<std::string>(),
                                 in.at("name").get<std::string>(), in.at("values"));
    });
    ui.commands.add("editPlugins", [&](const json& in) { plugins.edit(in.at("plugins")); });
    ui.feed.watch(
        [&] {
            return std::tuple(plugins.part().revision(), editor.document().files().revision(),
                              plugins.outdated());
        },
        [&] { return pluginsMessage(plugins, editor.pluginTools()); });
}

}  // namespace stageforge
