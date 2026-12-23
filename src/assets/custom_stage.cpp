#include "assets/custom_stage.hpp"

#include <algorithm>
#include <array>
#include <nlohmann/json.hpp>

#include "assets/land_file.hpp"
#include "assets/solid_mesh.hpp"
#include "scene/layout_patch.hpp"
#include "scene/light_json.hpp"
#include "stagekit/stage/hidden_faces.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "utility/json_numbers.hpp"
#include "utility/replace_file.hpp"
#include "utility/safe_path.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

constexpr std::string_view kSettings = "models.json";
constexpr const char* kLight = "light";
constexpr std::string_view kRoom = "R00_00.arc";
constexpr std::string_view kCommon = "Stg_00.arc";
constexpr std::string_view kLayout = "room.dzr";
constexpr std::size_t kRoomFile = 1;

json readSettings(const fs::path& folder) {
    return json::parse(stagekit::readText(folder / kSettings));
}

void writeSettings(const fs::path& folder, const json& settings) {
    replaceText(folder / kSettings, settings.dump(2) + "\n");
}

Scene readLayouts(const std::string& name, const stagekit::Archive& common,
                  const stagekit::Archive& room) {
    const std::string folder = "/res/Stage/" + name + "/";
    std::vector<LayoutFile> files;
    files.push_back(
        {folder + std::string(kCommon), "dzs/stage.dzs", std::nullopt, common.get("stage.dzs")});
    files.push_back({folder + std::string(kRoom), "dzr/room.dzr", 0U, room.get(kLayout)});
    return {name, std::move(files)};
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
        out.land = std::make_shared<const Land>(readLand(safePath(folder, out.model)));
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

void setLight(const fs::path& folder, const StageLight& light, SkyCache& skies, CustomStage& out) {
    out.sky = skies.load(folder, light.sky);
    out.stage.setEnvironment(stagekit::makeEnvironment(light.day, out.sky->files));
}

void place(const CustomModel& model, const Object& object, stagekit::Room& room) {
    const stagekit::Matrix matrix = object.placement().matrix();
    stagekit::Scene scene = model.scene;
    for (stagekit::SceneObject& part : scene.objects) {
        part.matrix = matrix * part.matrix;
        part.drawn = part.drawn && object.use != ModelUse::Barrier;
    }
    scene.addTo(room);
    room.addCollisionAt(model.collision(object.use), matrix);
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

const stagekit::Collision& CustomStage::collision() const {
    return stage.rooms().front().collision();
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
        if (object.land) {
            writeLand(safePath(folder, object.model), *object.land);
        }
        list.push_back(toJson(object));
    }
    settings["models"] = std::move(list);
    writeSettings(folder, settings);
}

FileTimes modelTimes(const fs::path& folder, const std::vector<Object>& objects) {
    FileTimes out;
    for (const Object& object : objects) {
        if (object.isModel()) {
            const fs::path file =
                folder / (object.land ? kPaintsFile : std::string_view(object.model));
            out[file] = fileTime(file);
        }
    }
    return out;
}

CustomStage buildStage(const fs::path& folder, const std::vector<Object>& objects,
                       StageCache& cache) {
    const std::string name = folder.filename().string();
    CustomStage out{stagekit::Stage(name, readSettings(folder).value("title", name)),
                    {},
                    {},
                    {},
                    {},
                    modelTimes(folder, objects)};
    out.stage.setKind(stagekit::StageKind::Field);
    stagekit::Room& room = out.stage.room(0);
    for (const Object& object : objects) {
        try {
            if (object.light) {
                setLight(folder, *object.light, cache.skies, out);
                continue;
            }
            const auto loaded = cache.models.load(folder, object);
            place(*loaded, object, room);
            out.models[modelKey(object.model)] = loaded;
        } catch (const std::exception& error) {
            out.problems.push_back(object.name + ": " + error.what());
        }
    }
    if (room.spawns().empty()) {
        room.addSpawn({});
    }
    std::vector<const stagekit::Model*> drawn;
    for (const stagekit::ModelBatch& batch : room.models()) {
        drawn.push_back(&batch.model());
    }
    out.solid = solidMesh(room.collision(), stagekit::findHiddenFaces(room.collision(), drawn));
    return out;
}

Scene makeScene(const CustomStage& custom, const std::vector<Object>& objects) {
    stagekit::Archive common;
    common.add("dzs", "stage.dzs", custom.stage.stageLayout());
    stagekit::Archive room;
    room.add("dzr", std::string(kLayout), custom.stage.roomLayout(custom.stage.rooms().front()));
    Scene out = readLayouts(custom.stage.name(), common, room);
    for (const Object& object : objects) {
        out.add(object);
    }
    return out;
}

std::map<std::string, stagekit::Bytes> exportFiles(const CustomStage& custom, const Scene& scene) {
    if (!custom.problems.empty()) {
        stagekit::fail("{}", custom.problems.front());
    }
    const std::string folder = "res/Stage/" + scene.stage() + "/";
    const std::string room = folder + std::string(kRoom);
    std::map<std::string, stagekit::Bytes> out;
    for (auto& [name, data] : custom.stage.build()) {
        out[folder + name] = std::move(data);
    }
    const auto built = stagekit::Archive::read(out.at(room));
    stagekit::Archive patched(built.root());
    for (const auto& [group, files] : built.folders()) {
        for (const auto& [member, data] : files) {
            patched.add(group, member, member == kLayout ? patchLayout(scene, kRoomFile) : data);
        }
    }
    out[room] = patched.write();
    return out;
}

}  // namespace stageforge
