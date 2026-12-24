#pragma once

#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "utility/file_time.hpp"

namespace stageforge {

enum class AssetKind { Model, Picture, Motion };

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
    FileTime changed;
    bool operator==(const ScriptFile&) const = default;
};

class ProjectFiles {
public:
    explicit ProjectFiles(std::filesystem::path root) { open(std::move(root)); }

    void open(std::filesystem::path root);
    void scan();
    void addFolder(const std::string& parent, const std::string& name);
    void add(const std::string& folder, const std::filesystem::path& file);

    [[nodiscard]] std::filesystem::path stage(const std::string& name) const;
    [[nodiscard]] std::filesystem::path assets() const;
    [[nodiscard]] std::filesystem::path asset(const std::string& path) const;
    [[nodiscard]] AssetKind kindOf(const std::string& path) const;
    [[nodiscard]] const std::vector<std::string>& folders() const { return found_.folders; }
    [[nodiscard]] const std::vector<AssetFile>& files() const { return found_.files; }
    [[nodiscard]] const std::vector<ScriptFile>& scripts() const { return found_.scripts; }
    [[nodiscard]] const std::filesystem::path& root() const { return root_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    struct Found {
        std::vector<std::string> folders;
        std::vector<AssetFile> files;
        std::vector<ScriptFile> scripts;
        bool operator==(const Found&) const = default;
    };

    void findAssets(Found& out) const;
    void findScripts(Found& out) const;

    std::filesystem::path root_;
    Found found_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
