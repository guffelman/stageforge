#include "project/plugin_sources.hpp"

#include <algorithm>
#include <iostream>
#include <nlohmann/json.hpp>
#include <utility>

#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

FolderStamp stampOf(const fs::path& folder) {
    FolderStamp out;
    for (auto entry = fs::recursive_directory_iterator(folder);
         entry != fs::recursive_directory_iterator(); ++entry) {
        if (entry->path().filename().string().starts_with('.')) {
            if (entry->is_directory()) {
                entry.disable_recursion_pending();
            }
        } else if (entry->is_regular_file()) {
            ++out.files;
            out.bytes += entry->file_size();
            out.newest = std::max<std::int64_t>(
                out.newest, entry->last_write_time().time_since_epoch().count());
        }
    }
    return out;
}

}  // namespace

PluginSources::PluginSources(fs::path file) : file_(std::move(file)) {
    if (!fs::exists(file_)) {
        return;
    }
    try {
        const json in = json::parse(stagekit::readText(file_));
        for (const json& one : in.at("plugins")) {
            sources_[one.at("copy").get<std::string>()] = {
                one.at("source").get<std::string>(),
                {one.at("files"), one.at("bytes"), one.at("newest")}};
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
                           {"newest", source.stamp.newest}});
    }
    stagekit::replaceText(file_, json{{"plugins", std::move(plugins)}}.dump(2) + "\n");
}

void PluginSources::note(const fs::path& copy, const fs::path& source) {
    sources_[fs::absolute(copy)] = {fs::absolute(source), stampOf(source)};
    save();
}

void PluginSources::forget(const fs::path& copy) {
    if (sources_.erase(fs::absolute(copy)) > 0) {
        save();
    }
}

std::optional<fs::path> PluginSources::newer(const fs::path& copy) const {
    const auto found = sources_.find(fs::absolute(copy));
    if (found == sources_.end()) {
        return std::nullopt;
    }
    const auto& [folder, stamp] = found->second;
    if (!fs::is_regular_file(folder / "plugin.json") || stampOf(folder) == stamp) {
        return std::nullopt;
    }
    return folder;
}

}  // namespace stageforge
