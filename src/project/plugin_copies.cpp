#include "project/plugin_copies.hpp"

#include <cstdint>
#include <format>
#include <functional>
#include <vector>

#include "project/project_files.hpp"
#include "project/sound_edit.hpp"
#include "stagekit/import/gltf_file.hpp"
#include "stagekit/project/scripts.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/xxhash64.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kModels = "models";
constexpr std::string_view kSounds = "sounds";

bool isSame(const fs::path& one, const fs::path& other) {
    return fs::is_regular_file(one) && fs::is_regular_file(other) &&
           fs::file_size(one) == fs::file_size(other) &&
           stagekit::readFile(one) == stagekit::readFile(other);
}

std::uint64_t hashOf(const fs::path& file) { return stagekit::xxHash64(stagekit::readFile(file)); }

using IsCopy = std::function<bool(const fs::path& file, const fs::path& before)>;
using Put = std::function<void(const fs::path& from, const fs::path& to)>;

void put(const fs::path& from, const fs::path& to) {
    stagekit::replaceFile(to, stagekit::readFile(from));
}

void refresh(const fs::path& copy, const fs::path& before, const fs::path& now,
             const IsCopy& isCopy, const Put& put) {
    if (!fs::is_regular_file(now) || !isCopy(copy, before)) {
        return;
    }
    for (const fs::path& part : stagekit::importer::modelParts(now)) {
        const fs::path target = stagekit::safePath(copy.parent_path(), part);
        if (!fs::exists(target) || isCopy(target, before.parent_path() / part)) {
            put(now.parent_path() / part, target);
        }
    }
    put(now, copy);
}

void refreshModels(const fs::path& project, const std::string& plugin, const fs::path& before,
                   const fs::path& now) {
    if (!fs::is_directory(before / kModels)) {
        return;
    }
    for (const auto& model : fs::directory_iterator(before / kModels)) {
        if (!model.is_regular_file() || !kindOfFile(model.path())) {
            continue;
        }
        const fs::path name = model.path().filename();
        const fs::path copy = fs::path(kModels) / std::format("{}_{}", plugin, name.string());
        for (const auto& stage : fs::directory_iterator(project)) {
            if (stage.is_directory() && stage.path().filename() != stagekit::kPlugins) {
                refresh(stage.path() / copy, model.path(), now / kModels / name, isSame, put);
            }
        }
    }
}

struct Copy {
    std::string file;
    fs::path source;
};

std::vector<Copy> copiesOf(const fs::path& plugin) {
    std::vector<Copy> out;
    if (fs::is_directory(plugin / kAssets)) {
        for (const auto& asset : fs::recursive_directory_iterator(plugin / kAssets)) {
            if (asset.is_regular_file() && kindOfFile(asset.path())) {
                const fs::path name = asset.path().lexically_relative(plugin);
                out.push_back({name.generic_string(), name});
            }
        }
    }
    for (const auto& [name, edit] : readSoundEdits(plugin / kSoundEdits)) {
        const fs::path source = edit.source;
        out.push_back({(kSounds / fs::path(name) / source.filename()).generic_string(), source});
    }
    return out;
}

}  // namespace

std::set<std::string> missingCopies(const fs::path& project, const fs::path& plugin) {
    std::set<std::string> out;
    for (const Copy& copy : copiesOf(plugin)) {
        if (!fs::exists(project / copy.file)) {
            out.insert(copy.file);
        }
    }
    return out;
}

FileHashes hashesOf(const fs::path& project, const std::set<std::string>& files) {
    FileHashes out;
    for (const std::string& file : files) {
        if (fs::is_regular_file(project / file)) {
            out[file] = hashOf(project / file);
        }
    }
    return out;
}

FileHashes refreshCopies(const fs::path& project, const fs::path& before, const fs::path& now,
                         FileHashes copies) {
    refreshModels(project, now.filename().string(), before, now);
    const auto nameOf = [&](const fs::path& file) {
        return file.lexically_relative(project).generic_string();
    };
    const auto isCopy = [&](const fs::path& file, const fs::path&) {
        const auto known = copies.find(nameOf(file));
        return known != copies.end() && fs::is_regular_file(file) && hashOf(file) == known->second;
    };
    const auto putCopy = [&](const fs::path& from, const fs::path& to) {
        put(from, to);
        copies[nameOf(to)] = hashOf(to);
    };
    for (const Copy& copy : copiesOf(before)) {
        refresh(project / copy.file, before / copy.source, now / copy.source, isCopy, putCopy);
    }
    return copies;
}

}  // namespace stageforge
