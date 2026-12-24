#include "ui/topics/topics.hpp"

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
const FileChoice kTexturePack{"texturePack", Dialog::OpenFolder};

json filesMessage(const ProjectFiles& files) {
    json assets = json::array();
    for (const AssetFile& file : files.files()) {
        assets.push_back({{"path", file.path}, {"kind", nameOf(file.kind)}});
    }
    json scripts = json::array();
    for (const ScriptFile& script : files.scripts()) {
        scripts.push_back({{"stage", script.stage}, {"name", script.name}});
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
            {"packs", std::move(packs)}};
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
    ui.commands.add("useAsset", [&](const json& in) {
        const auto path = in.at("path").get<std::string>();
        useFile(editor, files.kindOf(path), files.asset(path));
    });
    ui.commands.add("import", [&](const json&) {
        ui.picker.pick(kModels, [&](const fs::path& file) { dropFile(ui, editor, file); });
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

void dropFile(const UiPorts& ui, Editor& editor, const fs::path& file) {
    if (file.extension() == kProjectExtension) {
        ui.commands.perform({{"type", "openProject"}, {"path", file.string()}});
    } else {
        useFile(editor, kindOfFile(file).value_or(AssetKind::Model), file);
    }
}

}  // namespace stageforge
