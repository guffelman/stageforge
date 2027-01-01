#include "scene/level.hpp"
#include "ui/topics/topics.hpp"

#include <chrono>

#include "editor/prefab.hpp"
#include "project/prefab_files.hpp"
#include "stagekit/framework/option_json.hpp"
#include "stagekit/utility/error.hpp"
#include "ui/open_file.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;
using Dialog = FileChoice::Dialog;

const FileChoice kModels{"model", Dialog::OpenMany, "Models", typesOf({AssetKind::Model})};
const FileChoice kProjectAsset{
    "projectAsset", Dialog::OpenMany, "Models, pictures, animations and sounds",
    typesOf({AssetKind::Model, AssetKind::Picture, AssetKind::Motion, AssetKind::Sound})};
const FileChoice kModelCopy{"modelCopy", Dialog::Save, "Models and pictures",
                            "blend;glb;bmd;arc;png;bti"};
const FileChoice kPictureCopy{"pictureCopy", Dialog::Save, "Pictures", "bti;png"};
const FileChoice kTexturePack{"texturePack", Dialog::OpenFolder};

json timeOf(const stagekit::FileTime& changed) {
    using std::chrono::milliseconds;
    return changed
               ? json(std::chrono::duration_cast<milliseconds>(changed->time_since_epoch()).count())
               : json(0);
}

json filesMessage(const ProjectFiles& files) {
    json assets = json::array();
    for (const AssetFile& file : files.files()) {
        assets.push_back({{"path", file.path}, {"kind", nameOf(file.kind)}});
    }
    json scripts = json::array();
    for (const ScriptFile& script : files.scripts()) {
        scripts.push_back({{"stage", script.stage},
                           {"name", script.name},
                           {"changed", timeOf(script.changed)},
                           {"properties", propertiesToJson(script.info.properties)},
                           {"links", script.info.links},
                           {"events", script.info.events},
                           {"methods", script.info.methods},
                           {"tests", script.info.tests}});
    }
    json packs = json::array();
    for (const PackEntry& pack : files.packs()) {
        packs.push_back({{"name", pack.name}, {"on", pack.on}, {"pictures", pack.pictures}});
    }
    json shaders = json::array();
    for (const ShaderFile& shader : files.shaders()) {
        shaders.push_back({{"name", shader.name}, {"on", shader.on}, {"problem", shader.problem}});
    }
    return {{"type", "files"},
            {"folders", files.folders()},
            {"assets", std::move(assets)},
            {"scripts", std::move(scripts)},
            {"shaders", std::move(shaders)},
            {"packs", std::move(packs)},
            {"prefabs", files.prefabs()}};
}

void useFile(Editor& editor, AssetKind kind, const fs::path& file) {
    Document& document = editor.document();
    if (kind != AssetKind::Sound && document.models().isOpen()) {
        document.models().load(file);
        return;
    }
    switch (kind) {
        case AssetKind::Model: return editor.tools().addModel(file);
        case AssetKind::Motion:
            return document.animations().replace(editor.selection().modelKey(), file);
        case AssetKind::Sound: return document.sounds().load(file);
        case AssetKind::Picture:
            stagekit::fail("open the picture of the game that this should replace first");
    }
}

}  // namespace

void addFiles(const UiPorts& ui, Editor& editor) {
    ProjectFiles& files = editor.document().files();
    ui.commands.add("addAssets", [&](const json& in) {
        ui.picker.pick(kProjectAsset, [&, folder = in.at("folder").get<std::string>()](
                                          const fs::path& file) { files.add(folder, file); });
    });
    ui.commands.add("addFolder", [&](const json& in) {
        files.addFolder(in.at("parent").get<std::string>(), in.at("name").get<std::string>());
    });
    ui.commands.add("showAsset", [&](const json& in) {
        const fs::path file = files.asset(in.at("path").get<std::string>());
        fs::create_directories(files.assets());
        openFolder(fs::is_directory(file) ? file : file.parent_path());
    });
    ui.commands.add("convertAsset", [&](const json& in) {
        const auto path = in.at("path").get<std::string>();
        const bool isPicture = files.kindOf(path) == AssetKind::Picture;
        ui.picker.pick(isPicture ? kPictureCopy : kModelCopy, [&, path](const fs::path& target) {
            ui.feed.say("Converting " + fs::path(path).filename().string() + "...");
            editor.document().convertAsset(path, target);
        });
    });
    ui.commands.add("useAsset", [&](const json& in) {
        const auto path = in.at("path").get<std::string>();
        useFile(editor, files.kindOf(path), files.asset(path));
    });
    ui.commands.add("import", [&](const json&) {
        ui.picker.pick(kModels, [&](const fs::path& file) {
            dropFile(ui, editor, file);
            ui.feed.show("view");
        });
    });
    ui.feed.watch([&] { return files.revision(); }, [&] { return filesMessage(files); });
}

void addPacks(const UiPorts& ui, Editor& editor) {
    ProjectFiles& files = editor.document().files();
    ui.commands.add("addPack", [&](const json&) {
        ui.picker.pick(kTexturePack,
                       [&](const fs::path& folder) { editor.document().copyPack(folder); });
    });
    ui.commands.add("turnPack", [&](const json& in) {
        turnPack(files.root(), in.at("name").get<std::string>(), in.at("on").get<bool>());
        files.scan();
    });
    ui.commands.add("raisePack", [&](const json& in) {
        raisePack(files.root(), in.at("name").get<std::string>());
        files.scan();
    });
    ui.commands.add("showPack", [&](const json& in) {
        openFolder(packFolder(files.root(), in.at("name").get<std::string>()));
    });
}

void addPrefabs(const UiPorts& ui, Editor& editor) {
    ProjectFiles& files = editor.document().files();
    ui.commands.add("keepPrefab", [&](const json& in) {
        const auto title = in.at("title").get<std::string>();
        editor.tools().keepPrefab(title);
        ui.feed.say("Saved " + title + ". It is under Custom, Prefabs, ready for every stage");
    });
    ui.commands.add("addPrefab", [&](const json& in) {
        editor.tools().addPrefab(in.at("name").get<std::string>());
    });
    ui.commands.add("showPrefab", [&](const json& in) {
        openFolder(prefabFolder(files.root(), in.at("name").get<std::string>()));
    });
    ui.commands.add("removePrefab",
                    [&](const json& in) { files.removePrefab(in.at("name").get<std::string>()); });
}

void dropFile(const UiPorts& ui, Editor& editor, const fs::path& file) {
    if (file.extension() == stagekit::kProjectExtension) {
        ui.commands.perform({{"type", "openProject"}, {"path", file.string()}});
    } else {
        useFile(editor, kindOfFile(file).value_or(AssetKind::Model), file);
    }
}

}  // namespace stageforge
