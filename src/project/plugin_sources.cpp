#include "project/plugin_sources.hpp"

#include <algorithm>
#include <iostream>
#include <nlohmann/json.hpp>
#include <utility>

#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_text.hpp"
#include "stagekit/utility/xxhash64.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

constexpr std::string_view kBundledPlugins = "plugins";

bool isHidden(const fs::path& path) { return path.filename().string().starts_with('.'); }

template <typename Visit>
void eachFile(const fs::path& folder, const Visit& visit) {
    for (auto entry = fs::recursive_directory_iterator(folder);
         entry != fs::recursive_directory_iterator(); ++entry) {
        if (isHidden(entry->path())) {
            if (entry->is_directory()) {
                entry.disable_recursion_pending();
            }
        } else if (entry->is_regular_file()) {
            visit(*entry);
        }
    }
}

FileHashes hashesOf(const fs::path& folder) {
    FileHashes out;
    if (!fs::is_directory(folder)) {
        return out;
    }
    eachFile(folder, [&](const fs::directory_entry& file) {
        out[file.path().lexically_relative(folder).generic_string()] =
            stagekit::xxHash64(stagekit::readFile(file.path()));
    });
    return out;
}

bool isUpToDate(const FileHashes& copy, const FileHashes& before, const FileHashes& now) {
    return std::ranges::includes(copy, now) && std::ranges::none_of(before, [&](const auto& file) {
               return !now.contains(file.first) && copy.contains(file.first);
           });
}

bool isFromAnApp(const fs::path& folder) {
    const fs::path plugins = folder.parent_path();
    return plugins.filename() == kBundledPlugins &&
           (!fs::exists(plugins) || fs::exists(plugins.parent_path() / "data/actor_models.json"));
}

FolderStamp stampOf(const fs::path& folder) {
    FolderStamp out;
    eachFile(folder, [&](const fs::directory_entry& file) {
        ++out.files;
        out.bytes += file.file_size();
        out.newest =
            std::max(out.newest,
                     static_cast<std::int64_t>(file.last_write_time().time_since_epoch().count()));
    });
    return out;
}

}  // namespace

PluginSources::PluginSources(fs::path file) : file_(std::move(file)) { read(); }

void PluginSources::read() {
    if (!fs::exists(file_)) {
        return;
    }
    sources_.clear();
    try {
        const json in = stagekit::parseJson(stagekit::readText(file_));
        for (const json& one : in.at("plugins")) {
            const fs::path folder = one.at("source").get<std::string>();
            sources_[one.at("copy").get<std::string>()] = {
                folder,
                {one.at("files"), one.at("bytes"), one.at("newest")},
                one.value("hashes", FileHashes()),
                one.contains("bundled") ? one.at("bundled").get<bool>() : isFromAnApp(folder),
                one.value("address", ""),
                one.value("copies", FileHashes())};
        }
    } catch (const std::exception& error) {
        sources_.clear();
        std::cerr << file_.string() << ": " << error.what() << '\n';
    }
}

void PluginSources::save() const {
    if (file_.empty()) {
        return;
    }
    json plugins = json::array();
    for (const auto& [copy, source] : sources_) {
        plugins.push_back({{"copy", copy.string()},
                           {"source", source.folder.string()},
                           {"files", source.stamp.files},
                           {"bytes", source.stamp.bytes},
                           {"newest", source.stamp.newest},
                           {"hashes", source.files},
                           {"bundled", source.isBundled},
                           {"address", source.address},
                           {"copies", source.copies}});
    }
    stagekit::replaceText(file_, json{{"plugins", std::move(plugins)}}.dump(2) + "\n");
}

void PluginSources::change(const fs::path& copy, const std::function<void(Source&)>& edit) {
    read();
    edit(sources_[fs::absolute(copy)]);
    save();
}

void PluginSources::note(const fs::path& copy, const fs::path& source, const fs::path& bundled) {
    const fs::path from = fs::absolute(source);
    const bool isBundled = !bundled.empty() && from.parent_path() == fs::absolute(bundled);
    change(copy, [&](Source& one) {
        one = {from, stampOf(source), hashesOf(source), isBundled, {}, std::move(one.copies)};
    });
}

void PluginSources::noteGit(const fs::path& copy, const std::string& address) {
    change(copy, [&](Source& one) { one = {{}, {}, {}, false, address, std::move(one.copies)}; });
}

void PluginSources::noteCopies(const fs::path& copy, const FileHashes& files) {
    if (files.empty()) {
        return;
    }
    change(copy, [&](Source& one) {
        for (const auto& [file, hash] : files) {
            one.copies.insert_or_assign(file, hash);
        }
    });
}

FileHashes PluginSources::copies(const fs::path& copy) const {
    const auto found = sources_.find(fs::absolute(copy));
    return found != sources_.end() ? found->second.copies : FileHashes();
}

std::string PluginSources::gitAddress(const fs::path& copy) const {
    const auto found = sources_.find(fs::absolute(copy));
    return found != sources_.end() ? found->second.address : std::string();
}

fs::path PluginSources::folderOf(const Source& source, const fs::path& bundled) {
    if (bundled.empty() || !source.isBundled) {
        return source.folder;
    }
    const fs::path now = bundled / source.folder.filename();
    return fs::is_directory(now) ? now : source.folder;
}

std::optional<fs::path> PluginSources::newer(const fs::path& copy, const fs::path& bundled) {
    const auto found = sources_.find(fs::absolute(copy));
    if (found == sources_.end() || !found->second.address.empty()) {
        return std::nullopt;
    }
    const Source& source = found->second;
    const fs::path folder = folderOf(source, bundled);
    if (!fs::is_regular_file(folder / "plugin.json")) {
        return std::nullopt;
    }
    const FolderStamp stamp = stampOf(folder);
    if (folder == source.folder && stamp == source.stamp) {
        return std::nullopt;
    }
    FileHashes files = hashesOf(folder);
    if (files == source.files || isUpToDate(hashesOf(copy), source.files, files)) {
        change(copy, [&](Source& one) {
            one.folder = folder;
            one.stamp = stamp;
            one.files = std::move(files);
        });
        return std::nullopt;
    }
    return folder;
}

}  // namespace stageforge
