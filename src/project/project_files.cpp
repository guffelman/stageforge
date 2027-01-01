#include "project/project_files.hpp"

#include <algorithm>
#include <array>
#include <optional>
#include <utility>

#include "project/prefab_files.hpp"
#include "project/shaders.hpp"
#include "stagekit/import/file_kinds.hpp"
#include "stagekit/import/gltf_meshes.hpp"
#include "stagekit/project/scripts.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/project_paths.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

constexpr auto kExtensions = std::to_array<std::pair<std::string_view, AssetKind>>({
    {".glb", AssetKind::Model},    {".gltf", AssetKind::Model},  {".blend", AssetKind::Model},
    {".obj", AssetKind::Model},    {".ply", AssetKind::Model},   {".stl", AssetKind::Model},
    {".usd", AssetKind::Model},    {".usda", AssetKind::Model},  {".usdc", AssetKind::Model},
    {".usdz", AssetKind::Model},   {".png", AssetKind::Picture}, {".jpg", AssetKind::Picture},
    {".jpeg", AssetKind::Picture}, {".tga", AssetKind::Picture}, {".bmp", AssetKind::Picture},
    {".fbx", AssetKind::Motion},   {".bvh", AssetKind::Motion},  {".bck", AssetKind::Motion},
    {".wav", AssetKind::Sound},    {".mp3", AssetKind::Sound},   {".flac", AssetKind::Sound},
});

bool isHidden(const fs::path& path) { return path.filename().string().starts_with('.'); }

void copyNew(const fs::path& from, const fs::path& to) {
    if (fs::exists(to)) {
        stagekit::fail("{} is there already", to.filename().string());
    }
    fs::create_directories(to.parent_path());
    fs::copy_file(from, to);
}

fs::path featuresOf(const stagekit::IGame& game) {
    const stagekit::IModBuilder* mods = game.mods();
    return mods != nullptr ? mods->featuresFolder() : fs::path();
}

}  // namespace

std::string typesOf(std::initializer_list<AssetKind> kinds) {
    std::string out;
    for (const auto& [extension, kind] : kExtensions) {
        if (std::ranges::find(kinds, kind) != kinds.end()) {
            out += out.empty() ? "" : ";";
            out += extension.substr(1);
        }
    }
    return out;
}

std::optional<AssetKind> kindOfFile(const fs::path& file) {
    const auto found = std::ranges::find(kExtensions, stagekit::lowerExtension(file),
                                         &std::pair<std::string_view, AssetKind>::first);
    return found != kExtensions.end() ? std::optional(found->second) : std::nullopt;
}

std::string_view nameOf(AssetKind kind) {
    switch (kind) {
        case AssetKind::Model: return "model";
        case AssetKind::Picture: return "picture";
        case AssetKind::Motion: return "motion";
        case AssetKind::Sound: return "sound";
    }
    return {};
}

void ProjectFiles::open(fs::path root) { open(std::move(root), featuresOf(*game_)); }

ProjectFiles ProjectFiles::openedAt(fs::path root) const {
    ProjectFiles out = *this;
    out.open(std::move(root));
    return out;
}

void ProjectFiles::open(fs::path root, fs::path features) {
    extensions_ = {std::move(root), std::move(features)};
    found_ = {};
    ++revision_;
    scan();
}

void ProjectFiles::useGame(const stagekit::IGame& game) {
    fs::path features = featuresOf(game);
    game_ = &game;
    open(root(), std::move(features));
}

fs::path ProjectFiles::stage(const std::string& name) const {
    return name.empty() ? root() : stagekit::safePath(root(), name);
}

fs::path ProjectFiles::assets() const { return root() / kAssets; }

fs::path ProjectFiles::asset(const std::string& path) const {
    return path.empty() ? assets() : stagekit::safePath(assets(), path);
}

AssetKind ProjectFiles::kindOf(const std::string& path) const {
    const auto found = std::ranges::find(found_.files, path, &AssetFile::path);
    if (found == found_.files.end()) {
        stagekit::fail("{} is not in this project any more", path);
    }
    return found->kind;
}

void ProjectFiles::scan() {
    Found now;
    findAssets(now);
    findScripts(now);
    findShaders(now);
    findPluginFiles(now);
    now.packs = packsIn(root());
    now.prefabs = prefabsIn(root());
    if (now != found_) {
        found_ = std::move(now);
        ++revision_;
    }
}

void ProjectFiles::findAssets(Found& out) const {
    if (!fs::is_directory(assets())) {
        return;
    }
    for (const auto& entry : fs::recursive_directory_iterator(assets())) {
        const std::string path = entry.path().lexically_relative(assets()).generic_string();
        if (isHidden(entry.path())) {
            continue;
        }
        if (entry.is_directory()) {
            out.folders.push_back(path);
        } else if (const auto kind = kindOfFile(entry.path())) {
            out.files.push_back({path, *kind});
        }
    }
    std::ranges::sort(out.folders);
    std::ranges::sort(out.files, {}, &AssetFile::path);
}

void ProjectFiles::findScripts(Found& out) const {
    if (!fs::is_directory(root())) {
        return;
    }
    const auto add = [&](const std::string& stage, const fs::path& folder) {
        for (const std::string& name : stagekit::scriptsIn(folder)) {
            out.scripts.push_back(readScript(stage, folder, name));
        }
    };
    add("", root());
    for (const auto& entry : fs::directory_iterator(root())) {
        if (entry.is_directory()) {
            add(entry.path().filename().string(), entry.path());
        }
    }
    for (const std::string& name : extensionNames()) {
        const fs::path stage = fs::path(stagekit::kPlugins) / name;
        const fs::path folder = extensions_.folder(name);
        for (const fs::path& part :
             {fs::path(), fs::path(stagekit::kItemUses), fs::path(stagekit::kTests)}) {
            add(part.empty() ? stage.generic_string() : (stage / part).generic_string(),
                folder / part);
        }
    }
    std::ranges::sort(out.scripts, {},
                      [](const ScriptFile& script) { return std::tie(script.stage, script.name); });
}

std::set<std::string> ProjectFiles::extensionNames() const {
    std::set<std::string> out;
    if (fs::is_directory(root() / stagekit::kPlugins)) {
        for (const auto& entry : fs::directory_iterator(root() / stagekit::kPlugins)) {
            if (!isHidden(entry.path())) {
                out.insert(entry.path().filename().string());
            }
        }
    }
    for (const std::string& name : extensions_.featureNames()) {
        out.insert(name);
    }
    return out;
}

ScriptFile ProjectFiles::readScript(const std::string& stage, const fs::path& folder,
                                    const std::string& name) const {
    const fs::path file = stagekit::scriptFile(folder, name);
    const stagekit::FileTime changed = stagekit::fileTime(file);
    const auto before = std::ranges::find_if(found_.scripts, [&](const ScriptFile& script) {
        return script.stage == stage && script.name == name && script.changed == changed;
    });
    if (before != found_.scripts.end()) {
        return *before;
    }
    return {stage, name, changed, stagekit::readScriptInfo(stagekit::readText(file))};
}

void ProjectFiles::findShaders(Found& out) const {
    for (const Shader& shader : shadersIn(root())) {
        const stagekit::FileTime changed = stagekit::fileTime(shader.file);
        const auto before = std::ranges::find(found_.shaders, shader.name, &ShaderFile::name);
        if (before != found_.shaders.end() && before->changed == changed) {
            out.shaders.push_back(*before);
            out.shaders.back().on = shader.on;
            continue;
        }
        const std::string text = stagekit::readText(shader.file);
        out.shaders.push_back({shader.name, shader.on, changed, text, shaderCheck_(text)});
    }
}

void ProjectFiles::findPluginFiles(Found& out) const {
    if (!fs::is_directory(root() / stagekit::kPlugins)) {
        return;
    }
    const auto add = [&](const auto& entries) {
        for (const auto& entry : entries) {
            if (entry.is_regular_file()) {
                out.pluginFiles[entry.path()] = stagekit::fileTime(entry.path());
            }
        }
    };
    for (const auto& plugin : fs::directory_iterator(root() / stagekit::kPlugins)) {
        if (isHidden(plugin.path())) {
            continue;
        }
        for (const fs::path& folder :
             {plugin.path(), plugin.path() / stagekit::kTools, plugin.path() / stagekit::kRigs}) {
            if (fs::is_directory(folder)) {
                add(fs::directory_iterator(folder));
            }
        }
        for (const char* folder : {"scripts", "shaders"}) {
            if (fs::is_directory(plugin.path() / folder)) {
                add(fs::recursive_directory_iterator(plugin.path() / folder));
            }
        }
    }
}

void ProjectFiles::setShaderCheck(ShaderCheck check) {
    shaderCheck_ = std::move(check);
    found_.shaders.clear();
    scan();
}

std::map<std::string, std::string> ProjectFiles::workingShaders() const {
    std::map<std::string, std::string> out;
    for (const ShaderFile& shader : found_.shaders) {
        if (shader.on && shader.problem.empty()) {
            out[shader.name] = shader.text;
        }
    }
    return out;
}

void ProjectFiles::addPack(const PackEntry& pack) {
    stageforge::addPack(root(), pack);
    scan();
}

void ProjectFiles::removePrefab(const std::string& name) {
    if (std::ranges::find(found_.prefabs, name) == found_.prefabs.end()) {
        stagekit::fail("there is no prefab called {}", name);
    }
    fs::remove_all(prefabFolder(root(), name));
    scan();
}

std::vector<fs::path> ProjectFiles::packsOn() const {
    std::vector<fs::path> out;
    for (const PackEntry& pack : found_.packs) {
        if (pack.on) {
            out.push_back(packFolder(root(), pack.name));
        }
    }
    return out;
}

void ProjectFiles::addFolder(const std::string& parent, const std::string& name) {
    const fs::path folder = stagekit::safePath(asset(parent), name);
    if (fs::exists(folder)) {
        stagekit::fail("there is a folder called {} already", name);
    }
    fs::create_directories(folder);
    scan();
}

void ProjectFiles::add(const std::string& folder, const fs::path& file) {
    if (!kindOfFile(file)) {
        stagekit::fail("{} is not a model, picture, animation or sound", file.filename().string());
    }
    const fs::path target = asset(folder);
    for (const fs::path& part : stagekit::importer::modelParts(file)) {
        copyNew(file.parent_path() / part, stagekit::safePath(target, part));
    }
    const fs::path list = stagekit::importer::textureListFile(file);
    if (stagekit::isModelFile(file) && fs::exists(list)) {
        copyNew(list, target / list.filename());
    }
    copyNew(file, target / file.filename());
    scan();
}

}  // namespace stageforge
