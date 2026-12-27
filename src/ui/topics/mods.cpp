#include "editor/start_game.hpp"
#include "play/mod_clashes.hpp"
#include "stagekit/framework/option_json.hpp"
#include "ui/topics/option_json.hpp"
#include "ui/topics/topics.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

const FileChoice kMod{"mod", FileChoice::Dialog::OpenFolder};

json modMessage(const Playtest& playtest, const OtherMod& mod) {
    const fs::path& folder = mod.folder;
    json out{{"folder", folder.string()},
             {"name", folder.filename().string()},
             {"version", ""},
             {"author", ""},
             {"on", mod.on},
             {"groups", json::array()}};
    try {
        const stagekit::ModInfo info =
            stagekit::required(playtest.chosenGame().mods(), playtest.chosenGame()).readMod(folder);
        out["name"] = info.name;
        out["version"] = info.version;
        out["author"] = info.author;
        out["groups"] = optionsJson(playtest.modOptions(folder));
        out["problem"] = nullptr;
    } catch (const std::exception& error) {
        out["problem"] = error.what();
    }
    return out;
}

json modsMessage(const Playtest& playtest) {
    const OtherMods& others = playtest.otherMods();
    json mods = json::array();
    for (const OtherMod& mod : others.list()) {
        mods.push_back(modMessage(playtest, mod));
    }
    return {{"type", "otherMods"},
            {"mods", std::move(mods)},
            {"changed", others.changed()},
            {"restartsGame", others.restartsGame()}};
}

json clashesMessage(const Document& document, const Playtest& playtest) {
    std::vector<fs::path> folders = playtest.otherMods().inUse();
    folders.insert(folders.begin(), document.modFolder());
    std::vector<NamedMod> mods;
    for (const fs::path& folder : folders) {
        if (const json about = modMessage(playtest, {folder}); about.at("problem").is_null()) {
            mods.push_back({about.at("name").get<std::string>(), folder});
        }
    }
    json clashes = json::array();
    const stagekit::IModBuilder* builder = playtest.chosenGame().mods();
    if (builder == nullptr) {
        return {{"type", "clashes"}, {"clashes", std::move(clashes)}};
    }
    for (const auto& [first, second, shared] : findClashes(*builder, mods)) {
        clashes.push_back({{"first", first}, {"second", second}, {"shared", shared}});
    }
    return {{"type", "clashes"}, {"clashes", std::move(clashes)}};
}

}  // namespace

void addOtherMods(const UiPorts& ui, Editor& editor, Playtest& playtest, LiveStage& live) {
    ui.commands.add("addMod", [&](const json&) {
        ui.picker.pick(kMod, [&](const fs::path& folder) { playtest.addMod(folder); });
    });
    ui.commands.add("removeMod", [&](const json& in) {
        playtest.removeMod(in.at("folder").get<std::string>());
    });
    ui.commands.add("setModOn", [&](const json& in) {
        playtest.setModOn(in.at("folder").get<std::string>(), in.at("on").get<bool>());
    });
    ui.commands.add("setModOption", [&](const json& in) {
        playtest.setModOption(in.at("folder").get<std::string>(), in.at("id").get<std::string>(),
                              stagekit::readOptionValue(in.at("value")));
    });
    ui.commands.add("resetModOptions", [&](const json& in) {
        playtest.resetModOptions(in.at("folder").get<std::string>());
    });
    ui.commands.add("restartOnChange",
                    [&](const json& in) { playtest.setRestartOnChange(in.at("on").get<bool>()); });
    ui.commands.add("restartHere", [&](const json&) { restartHere(editor, playtest, live); });
    ui.feed.watch([&] { return playtest.otherMods().revision() + playtest.revision(); },
                  [&] { return modsMessage(playtest); });
    ui.feed.watch(
        [&] {
            return std::pair(playtest.otherMods().revision() + playtest.revision(),
                             editor.document().unsaved());
        },
        [&] { return clashesMessage(editor.document(), playtest); });
}

}  // namespace stageforge
