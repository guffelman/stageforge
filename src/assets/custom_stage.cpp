#include "assets/custom_stage.hpp"

#include "assets/land_file.hpp"
#include "assets/solid_mesh.hpp"
#include "assets/stage_file.hpp"
#include "scene/layout_patch.hpp"
#include "stagekit/stage/hidden_faces.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kRoom = "R00_00.arc";
constexpr std::string_view kCommon = "Stg_00.arc";
constexpr std::string_view kLayout = "room.dzr";

Scene readLayouts(const std::string& name, const stagekit::Archive& common,
                  const stagekit::Archive& room) {
    const std::string folder = "/res/Stage/" + name + "/";
    std::vector<LayoutFile> files;
    files.push_back(
        {folder + std::string(kCommon), "dzs/stage.dzs", std::nullopt, common.get("stage.dzs")});
    files.push_back({folder + std::string(kRoom), "dzr/room.dzr", 0U, room.get(kLayout)});
    return {name, std::move(files)};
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

const stagekit::Collision& CustomStage::collision() const {
    return stage.rooms().front().collision();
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
    CustomStage out{
        stagekit::Stage(name, stageTitle(folder)), {}, {}, {}, {}, modelTimes(folder, objects)};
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
