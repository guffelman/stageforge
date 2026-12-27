#include "play/save_library.hpp"

#include <algorithm>
#include <charconv>
#include <iostream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <ranges>
#include <utility>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {

using nlohmann::json;
namespace fs = std::filesystem;
namespace {

constexpr int kDeepest = 4;

std::pair<unsigned, std::string> sortKey(const SaveFile& save) {
    std::string name = save.file.filename().string();
    unsigned number = 0;
    std::from_chars(name.data(), name.data() + name.size(), number);
    return {number, std::move(name)};
}

std::vector<fs::path> saveFilesIn(const fs::path& root, const stagekit::IFramework& framework) {
    std::vector<fs::path> files;
    if (!fs::is_directory(root)) {
        return files;
    }
    const auto options = fs::directory_options::skip_permission_denied;
    for (auto each = fs::recursive_directory_iterator(root, options);
         each != fs::recursive_directory_iterator(); ++each) {
        if (each.depth() == kDeepest) {
            each.disable_recursion_pending();
        }
        if (each->is_regular_file() && framework.isSave(each->path())) {
            files.push_back(each->path());
        }
    }
    return files;
}

}  // namespace

SaveLibrary::SaveLibrary(fs::path settings, fs::path bundled)
    : settings_(std::move(settings)), bundled_(std::move(bundled)) {
    try {
        read();
    } catch (const std::exception& error) {
        kept_.clear();
        std::cerr << settings_.string() << ": " << error.what() << '\n';
    }
}

std::optional<stagekit::SaveChoice> SaveLibrary::chosen() const {
    const auto kept = kept_.find(framework_->id());
    if (kept == kept_.end() || !kept->second.choice ||
        !fs::is_regular_file(kept->second.choice->file)) {
        return std::nullopt;
    }
    return kept->second.choice;
}

void SaveLibrary::use(const stagekit::IFramework& framework, const fs::path& program) {
    framework_ = &framework;
    program_ = program;
    scan();
}

void SaveLibrary::scan() {
    folders_.clear();
    addFound(framework_->title() + " saves", framework_->savesFolder(program_));
    addFound("Save database", bundled_ / framework_->id());
    for (const fs::path& root : kept_[framework_->id()].folders) {
        std::vector<SaveFolder> found = find(root.filename().string(), root);
        if (found.empty() || found.front().path != root) {
            found.insert(found.begin(), {.title = root.filename().string(), .path = root});
        }
        found.front().added = true;
        std::ranges::move(found, std::back_inserter(folders_));
    }
    ++revision_;
}

void SaveLibrary::addFound(const std::string& title, const fs::path& root) {
    std::ranges::move(find(title, root), std::back_inserter(folders_));
}

std::vector<SaveFolder> SaveLibrary::find(const std::string& title, const fs::path& root) const {
    std::map<fs::path, SaveFolder> found;
    for (const fs::path& file : saveFilesIn(root, *framework_)) {
        try {
            SaveFile save{file, framework_->savedGames(file)};
            const fs::path inside = file.parent_path().lexically_relative(root);
            SaveFolder& folder = found[inside];
            folder.title = inside == "." ? title : title + " / " + inside.generic_string();
            folder.path = inside == "." ? root : file.parent_path();
            folder.files.push_back(std::move(save));
        } catch (const std::exception& error) {
            std::cerr << file.string() << ": " << error.what() << '\n';
        }
    }
    std::vector<SaveFolder> out;
    for (SaveFolder& folder : found | std::views::values) {
        std::ranges::sort(folder.files, {}, sortKey);
        out.push_back(std::move(folder));
    }
    return out;
}

void SaveLibrary::choose(const std::optional<stagekit::SaveChoice>& choice) {
    kept_[framework_->id()].choice = choice;
    write();
}

void SaveLibrary::chooseFile(const fs::path& file) {
    const std::vector<stagekit::SavedGame> games = framework_->savedGames(file);
    if (games.empty()) {
        stagekit::fail("{} has no saved games", file.filename().string());
    }
    choose(stagekit::SaveChoice{file, games.front().slot});
}

void SaveLibrary::addFolder(const fs::path& folder) {
    if (find("", folder).empty()) {
        stagekit::fail("there are no saves in {}", folder.string());
    }
    if (std::ranges::find(folders_, folder, &SaveFolder::path) == folders_.end()) {
        kept_[framework_->id()].folders.push_back(folder);
        scan();
        write();
    }
}

void SaveLibrary::removeFolder(const fs::path& folder) {
    std::erase(kept_[framework_->id()].folders, folder);
    scan();
    write();
}

void SaveLibrary::read() {
    if (!fs::is_regular_file(settings_)) {
        return;
    }
    const json all = json::parse(stagekit::readText(settings_));
    for (const auto& [id, in] : all.items()) {
        Kept& kept = kept_[id];
        for (const json& folder : in.at("folders")) {
            kept.folders.emplace_back(folder.get<std::string>());
        }
        if (const auto file = in.find("file"); file != in.end()) {
            kept.choice = {file->get<std::string>(), in.at("slot").get<unsigned>()};
        }
    }
}

void SaveLibrary::write() {
    json out = json::object();
    for (const auto& [id, kept] : kept_) {
        json& each = out[id];
        each["folders"] = json::array();
        for (const fs::path& folder : kept.folders) {
            each["folders"].push_back(folder.string());
        }
        if (kept.choice) {
            each["file"] = kept.choice->file.string();
            each["slot"] = kept.choice->slot;
        }
    }
    ++revision_;
    stagekit::replaceText(settings_, out.dump(2) + "\n");
}

}  // namespace stageforge
