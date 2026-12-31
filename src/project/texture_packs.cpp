#include "project/texture_packs.hpp"

#include <algorithm>
#include <format>
#include <nlohmann/json.hpp>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_text.hpp"
#include "stagekit/utility/project_paths.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

constexpr std::string_view kFolder = "textures";
constexpr std::string_view kList = "packs.json";

void write(const fs::path& root, const std::vector<PackEntry>& packs) {
    json out = json::array();
    for (const auto& [name, on, pictures] : packs) {
        out.push_back({{"name", name}, {"on", on}, {"pictures", pictures}});
    }
    fs::create_directories(root / kFolder);
    stagekit::replaceText(root / kFolder / kList, out.dump(2) + "\n");
}

std::vector<PackEntry>::iterator find(std::vector<PackEntry>& packs, const std::string& name) {
    const auto found = std::ranges::find(packs, name, &PackEntry::name);
    if (found == packs.end()) {
        stagekit::fail("there is no texture pack called {} any more", name);
    }
    return found;
}

}  // namespace

fs::path packFolder(const fs::path& root, const std::string& name) {
    return stagekit::safePath(root / kFolder, name);
}

std::vector<PackEntry> packsIn(const fs::path& root) {
    std::vector<PackEntry> out;
    const fs::path list = root / kFolder / kList;
    if (!fs::is_regular_file(list)) {
        return out;
    }
    try {
        for (const json& pack : stagekit::parseJson(stagekit::readText(list))) {
            PackEntry entry{pack.at("name").get<std::string>(), pack.at("on").get<bool>(),
                            pack.at("pictures").get<std::size_t>()};
            if (fs::is_directory(packFolder(root, entry.name))) {
                out.push_back(std::move(entry));
            }
        }
    } catch (const json::exception& error) {
        stagekit::fail("{} is damaged and was left as it is: {}", list.string(), error.what());
    }
    return out;
}

std::string newPackName(const fs::path& root, const fs::path& from) {
    const std::string base = stagekit::plainName(from.filename().string(), "pack");
    std::string name = base;
    for (int number = 2; fs::exists(packFolder(root, name)); ++number) {
        name = std::format("{}_{}", base, number);
    }
    return name;
}

void addPack(const fs::path& root, const PackEntry& pack) {
    std::vector<PackEntry> packs = packsIn(root);
    packs.insert(packs.begin(), pack);
    write(root, packs);
}

void turnPack(const fs::path& root, const std::string& name, bool on) {
    std::vector<PackEntry> packs = packsIn(root);
    find(packs, name)->on = on;
    write(root, packs);
}

void raisePack(const fs::path& root, const std::string& name) {
    std::vector<PackEntry> packs = packsIn(root);
    const auto pack = find(packs, name);
    std::rotate(packs.begin(), pack, pack + 1);
    write(root, packs);
}

}  // namespace stageforge
