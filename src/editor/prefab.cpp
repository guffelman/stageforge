#include "editor/prefab.hpp"

#include <algorithm>
#include <nlohmann/json.hpp>
#include <string_view>
#include <utility>

#include "scene/level.hpp"
#include "stagekit/level/saved_object.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_numbers.hpp"
#include "stagekit/utility/project_paths.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

constexpr std::string_view kPrefabs = "prefabs";
constexpr std::string_view kPrefabFile = "prefab.json";

json linksToJson(const Object& object, const std::vector<Object>& objects) {
    json out = json::array();
    for (const auto& [name, method, id] : object.scriptLinks) {
        const auto target = std::ranges::find(objects, id, &Object::id) - objects.begin();
        out.push_back({{"name", name}, {"method", method}, {"object", target}});
    }
    return out;
}

std::vector<ScriptLink> readLinks(const json& in, const std::vector<Object>& objects) {
    std::vector<ScriptLink> out;
    for (const json& link : in) {
        const auto target = stagekit::checkedNumber<std::uint32_t>(link.at("object"));
        out.push_back({link.at("name").get<std::string>(), link.at("method").get<std::string>(),
                       objects.at(target).id});
    }
    return out;
}

}  // namespace

fs::path prefabFolder(const fs::path& root, const std::string& name) {
    if (name.empty()) {
        stagekit::fail("a prefab needs a name");
    }
    return stagekit::safePath(root / kPrefabs, name);
}

std::vector<std::string> prefabsIn(const fs::path& root) {
    std::vector<std::string> out;
    if (!fs::is_directory(root / kPrefabs)) {
        return out;
    }
    for (const auto& entry : fs::directory_iterator(root / kPrefabs)) {
        if (fs::exists(entry.path() / kPrefabFile)) {
            out.push_back(entry.path().filename().string());
        }
    }
    std::ranges::sort(out);
    return out;
}

void writePrefab(const fs::path& root, const std::string& title, ObjectGroup group) {
    if (group.objects.empty()) {
        stagekit::fail("select what the prefab should hold first");
    }
    if (std::ranges::any_of(group.objects, [](const Object& one) { return one.land != nullptr; })) {
        stagekit::fail("land belongs to its stage, and cannot be part of a prefab");
    }
    const std::string name = stagekit::plainName(title, "prefab");
    const fs::path folder = prefabFolder(root, name);
    if (fs::exists(folder / kPrefabFile)) {
        stagekit::fail("there is a prefab called {} already", name);
    }
    moveInto(group, folder);
    const stagekit::Vec3 middle = group.objects.front().position;
    json out = json::array();
    for (Object& object : group.objects) {
        object.position = object.position - middle;
        json& item = out.emplace_back(savedObject(object));
        item["links"] = linksToJson(object, group.objects);
    }
    fs::create_directories(folder);
    stagekit::replaceText(folder / kPrefabFile, out.dump(2) + "\n");
}

ObjectGroup readPrefab(const fs::path& root, const std::string& name) {
    ObjectGroup out{prefabFolder(root, name), {}};
    const json in = json::parse(stagekit::readText(out.folder / kPrefabFile));
    if (!in.is_array() || in.empty()) {
        stagekit::fail("the prefab {} is empty", name);
    }
    for (const json& item : in) {
        Object& object = out.objects.emplace_back(level::readSavedObject(item));
        object.id = static_cast<ObjectId>(out.objects.size());
    }
    for (std::size_t index = 0; index < in.size(); ++index) {
        out.objects[index].scriptLinks = readLinks(in[index].at("links"), out.objects);
    }
    return out;
}

}  // namespace stageforge
