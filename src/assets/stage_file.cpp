#include "assets/stage_file.hpp"

#include <algorithm>
#include <nlohmann/json.hpp>

#include "assets/land_file.hpp"
#include "scene/light_json.hpp"
#include "stagekit/stage/stage.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "utility/json_numbers.hpp"
#include "utility/safe_path.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

constexpr std::string_view kSettings = "models.json";
constexpr std::string_view kAdded = "added_models.json";
constexpr const char* kLight = "light";

json readSettings(const fs::path& folder) {
    return json::parse(stagekit::readText(folder / kSettings));
}

void writeSettings(const fs::path& folder, const json& settings) {
    stagekit::replaceText(folder / kSettings, settings.dump(2) + "\n");
}

Object readModel(const fs::path& folder, const json& in) {
    const json& file = in.is_string() ? in : in.at("file");
    Object out;
    out.tag = kModelList;
    out.file = kRoomFile;
    out.model = localPath(file.get<std::string>());
    out.name = fs::path(out.model).stem().string();
    if (in.is_object()) {
        out.name = in.value("name", out.name);
        out.position = readVec3(in.at("position"));
        out.angle = readAngle(in.at("angle"));
        out.scale = readVec3(in.at("scale"));
        out.use = readUse(in.value("use", nameOf(ModelUse::Solid)));
    }
    if (fs::path(out.model).extension() == kLandExtension) {
        out.land = std::make_shared<const Land>(readLand(stagekit::safePath(folder, out.model)));
    }
    return out;
}

json toJson(const Object& object) {
    return {{"file", object.model},
            {"name", object.name},
            {"use", nameOf(object.use)},
            {"position", {object.position.x, object.position.y, object.position.z}},
            {"angle", object.angle},
            {"scale", {object.scale.x, object.scale.y, object.scale.z}}};
}

void writeLandOf(const fs::path& folder, const Object& object) {
    if (object.land) {
        writeLand(stagekit::safePath(folder, object.model), *object.land);
    }
}

}  // namespace

bool isCustomStage(const fs::path& folder) { return fs::is_regular_file(folder / kSettings); }

std::vector<std::string> customStages(const fs::path& projects) {
    std::vector<std::string> out;
    if (!fs::is_directory(projects)) {
        return out;
    }
    for (const auto& entry : fs::directory_iterator(projects)) {
        if (isCustomStage(entry.path())) {
            out.push_back(entry.path().filename().string());
        }
    }
    std::ranges::sort(out);
    return out;
}

void createStage(const fs::path& folder, const fs::path& paints, const StageLight& light) {
    if (fs::exists(folder)) {
        stagekit::fail("{} already exists", folder.string());
    }
    const std::string name = folder.filename().string();
    // Refuses a name the game cannot load.
    (void)stagekit::Stage(name, name);
    fs::create_directories(folder / "models");
    fs::copy_file(paints, folder / kPaintsFile);
    writeSettings(folder, {{"title", name}});
    Object land = newLand();
    land.model = freeLandFile({}, {});
    writeOwnObjects(folder, {land, newLight(light)});
}

std::string stageTitle(const fs::path& folder) {
    return readSettings(folder).value("title", folder.filename().string());
}

std::vector<Object> readOwnObjects(const fs::path& folder) {
    const json settings = readSettings(folder);
    std::vector<Object> out;
    for (const json& model : settings.at("models")) {
        out.push_back(readModel(folder, model));
    }
    if (settings.contains(kLight)) {
        out.push_back(newLight(readLight(settings.at(kLight))));
    }
    return out;
}

void writeOwnObjects(const fs::path& folder, const std::vector<Object>& objects) {
    json settings = readSettings(folder);
    json list = json::array();
    settings.erase(kLight);
    for (const Object& object : objects) {
        if (object.light) {
            settings[kLight] = lightToJson(*object.light);
            continue;
        }
        writeLandOf(folder, object);
        list.push_back(toJson(object));
    }
    settings["models"] = std::move(list);
    writeSettings(folder, settings);
}

std::vector<Object> readAddedModels(const fs::path& folder, const Scene& scene) {
    std::vector<Object> out;
    if (!fs::exists(folder / kAdded)) {
        return out;
    }
    for (const json& in : json::parse(stagekit::readText(folder / kAdded))) {
        const auto room = checkedNumber<unsigned>(in.at("room"));
        const auto file = std::ranges::find(scene.files(), std::optional(room), &LayoutFile::room);
        if (file == scene.files().end()) {
            stagekit::fail("a model was added to room {}, which this stage does not have", room);
        }
        Object& model = out.emplace_back(readModel(folder, in));
        model.file = static_cast<std::size_t>(file - scene.files().begin());
    }
    return out;
}

void writeAddedModels(const fs::path& folder, const std::vector<Object>& objects,
                      const Scene& scene) {
    if (objects.empty()) {
        fs::remove(folder / kAdded);
        return;
    }
    json list = json::array();
    for (const Object& object : objects) {
        writeLandOf(folder, object);
        list.push_back(toJson(object));
        list.back()["room"] = scene.files().at(object.file).room.value_or(0);
    }
    stagekit::replaceText(folder / kAdded, list.dump(2) + "\n");
}

}  // namespace stageforge
