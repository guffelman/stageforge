#include "editor/plugin_items.hpp"

#include <algorithm>
#include <nlohmann/json.hpp>
#include <string>
#include <utility>

#include "courage/mod/mod_items.hpp"
#include "project/project_files.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_text.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

bool holds(const json& items, std::string_view name, const json& value) {
    return std::ranges::any_of(items, [&](const json& item) { return item.at(name) == value; });
}

int freeNumber(const json& items, const json& wanted) {
    if (!holds(items, "number", wanted)) {
        return wanted.get<int>();
    }
    for (const int number : stagekit::ownItemNumbers()) {
        if (!holds(items, "number", number)) {
            return number;
        }
    }
    stagekit::fail("the project has no room for another item");
}

void copyAsset(const std::string& name, const fs::path& plugin, const fs::path& root) {
    if (name.empty()) {
        return;
    }
    const fs::path from = stagekit::safePath(plugin / kAssets, name);
    const fs::path target = stagekit::safePath(root / kAssets, name);
    fs::create_directories(target.parent_path());
    fs::copy_file(from, target, fs::copy_options::skip_existing);
}

}  // namespace

void addPluginItems(const fs::path& plugin, const fs::path& root, PartEditor& items) {
    const fs::path file = plugin / "items.json";
    if (!fs::is_regular_file(file)) {
        return;
    }
    const json offered = stagekit::parseJson(stagekit::readText(file)).at("items");
    json held = items.held();
    for (json item : offered) {
        if (holds(held, "key", item.at("key"))) {
            continue;
        }
        item["number"] = freeNumber(held, item.at("number"));
        copyAsset(item.at("model"), plugin, root);
        copyAsset(item.at("picture"), plugin, root);
        held.push_back(std::move(item));
    }
    if (held != items.held()) {
        items.edit(std::move(held));
    }
}

}  // namespace stageforge
