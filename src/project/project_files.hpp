#pragma once

#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "project/texture_packs.hpp"
#include "stagekit/framework/script_info.hpp"
#include "stagekit/import/file_time.hpp"
#include "stagekit/plugin/game.hpp"
#include "stagekit/project/extensions.hpp"

namespace stageforge {

inline constexpr std::string_view kAssets = "assets";

enum class AssetKind { Model, Picture, Motion, Sound };

[[nodiscard]] std::string_view nameOf(AssetKind kind);
[[nodiscard]] std::string typesOf(std::initializer_list<AssetKind> kinds);
[[nodiscard]] std::optional<AssetKind> kindOfFile(const std::filesystem::path& file);

struct AssetFile {
    std::string path;
    AssetKind kind = AssetKind::Model;
    bool operator==(const AssetFile&) const = default;
};

struct ScriptFile {
    std::string stage;
    std::string name;
    stagekit::FileTime changed;
    stagekit::ScriptInfo info;
    bool operator==(const ScriptFile&) const = default;
};

struct ShaderFile {
    std::string name;
    bool on = true;
    stagekit::FileTime changed;
    std::string text;
    std::string problem;
    bool operator==(const ShaderFile&) const = default;
};

class ProjectFiles {
public:
    using ShaderCheck = std::function<std::string(std::string_view)>;

    ProjectFiles(std::filesystem::path root, const stagekit::IGame& game) : game_(&game) {
        open(std::move(root));
    }

    void open(std::filesystem::path root);
    [[nodiscard]] ProjectFiles openedAt(std::filesystem::path root) const;
    void useGame(const stagekit::IGame& game);
    void setShaderCheck(ShaderCheck check);
    void scan();
    void addFolder(const std::string& parent, const std::string& name);
    void add(const std::string& folder, const std::filesystem::path& file);
    void addPack(const PackEntry& pack);
    void removePrefab(const std::string& name);

    [[nodiscard]] std::filesystem::path stage(const std::string& name) const;
    [[nodiscard]] std::filesystem::path assets() const;
    [[nodiscard]] std::filesystem::path asset(const std::string& path) const;
    [[nodiscard]] AssetKind kindOf(const std::string& path) const;
    [[nodiscard]] const std::vector<std::string>& folders() const { return found_.folders; }
    [[nodiscard]] const std::vector<AssetFile>& files() const { return found_.files; }
    [[nodiscard]] const std::vector<ScriptFile>& scripts() const { return found_.scripts; }
    [[nodiscard]] const std::vector<ShaderFile>& shaders() const { return found_.shaders; }
    [[nodiscard]] const std::vector<std::string>& prefabs() const { return found_.prefabs; }
    [[nodiscard]] std::map<std::string, std::string> workingShaders() const;
    [[nodiscard]] const std::vector<PackEntry>& packs() const { return found_.packs; }
    [[nodiscard]] std::vector<std::filesystem::path> packsOn() const;
    [[nodiscard]] const std::filesystem::path& root() const { return extensions_.root(); }
    [[nodiscard]] const stagekit::Extensions& extensions() const { return extensions_; }
    [[nodiscard]] const stagekit::IGame& game() const { return *game_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    void open(std::filesystem::path root, std::filesystem::path features);
    struct Found {
        std::vector<std::string> folders;
        std::vector<AssetFile> files;
        std::vector<ScriptFile> scripts;
        std::vector<ShaderFile> shaders;
        std::vector<PackEntry> packs;
        std::vector<std::string> prefabs;
        std::map<std::filesystem::path, stagekit::FileTime> pluginFiles;
        bool operator==(const Found&) const = default;
    };

    void findAssets(Found& out) const;
    void findScripts(Found& out) const;
    [[nodiscard]] std::set<std::string> extensionNames() const;
    [[nodiscard]] ScriptFile readScript(const std::string& stage,
                                        const std::filesystem::path& folder,
                                        const std::string& name) const;
    void findShaders(Found& out) const;
    void findPluginFiles(Found& out) const;

    const stagekit::IGame* game_;
    stagekit::Extensions extensions_;
    ShaderCheck shaderCheck_ = [](std::string_view) { return std::string(); };
    Found found_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
