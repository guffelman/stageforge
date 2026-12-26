#include "assets/custom_stage.hpp"

#include "assets/land_file.hpp"
#include "assets/solid_mesh.hpp"
#include "assets/stage_file.hpp"
#include "scene/layout_patch.hpp"
#include "scene/stage_light.hpp"
#include "stagekit/stage/baked_light.hpp"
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

void setLight(const fs::path& folder, const StageLight& light, bool baked, SkyCache& skies,
              CustomStage& out) {
    out.sky = skies.load(folder, light.sky);
    out.stage.setEnvironment(stagekit::makeEnvironment(
        baked ? stagekit::behindBakedLight(light.day) : light.day, out.sky->files));
}

const StageLight* bakedLight(const std::vector<Object>& objects) {
    const auto found = std::ranges::find_if(
        objects, [](const Object& object) { return object.light && object.light->baked; });
    return found != objects.end() ? found->light.get() : nullptr;
}

void measureWaters(const std::vector<Object>& objects, CustomStage& stage) {
    for (const Object& object : objects) {
        const auto model = stage.models.find(modelKey(object));
        if (!object.isModel() || object.use != ModelUse::Water || model == stage.models.end()) {
            continue;
        }
        stagekit::Bounds area;
        const stagekit::Matrix matrix = object.placement().matrix();
        for (const stagekit::Triangle& triangle : model->second->shape.triangles) {
            for (const stagekit::Vec3& corner : triangle.corners) {
                area.add(matrix.point(corner));
            }
        }
        stage.waters.push_back({object.position, stagekit::measureWater(stage.collision(), area)});
    }
}

std::string stageFolder(const std::string& stage) { return "res/Stage/" + stage + "/"; }

}  // namespace

const stagekit::Collision& CustomStage::collision() const {
    return stage.rooms().front().collision();
}

void placeModel(const CustomModel& model, const Object& object, stagekit::Room& room) {
    if (object.isCreature()) {
        return;
    }
    const stagekit::Matrix matrix = object.placement().matrix();
    stagekit::Scene scene = model.scene;
    for (stagekit::SceneObject& part : scene.objects) {
        part.matrix = matrix * part.matrix;
        part.drawn = part.drawn && object.use != ModelUse::Barrier;
    }
    scene.lamps = lampsOf(model, object);
    scene.addTo(room);
    room.addCollisionAt(model.collision(object.use), matrix);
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
                       StageCache& cache, StageUse use) {
    const std::string name = folder.filename().string();
    CustomStage out{
        stagekit::Stage(name, stageTitle(folder)), {}, {}, {}, {}, modelTimes(folder, objects), {}};
    out.stage.setSettings({.kind = stagekit::StageKind::Field, .saveSlot = saveSlot(folder)});
    stagekit::Room& room = out.stage.room(0);
    const StageLight* const baked = use == StageUse::Play ? bakedLight(objects) : nullptr;
    if (baked != nullptr) {
        room.setLongestEdge(stagekit::kBakedEdge);
    }
    for (const Object& object : objects) {
        try {
            if (object.light) {
                setLight(folder, *object.light, baked != nullptr, cache.skies, out);
                continue;
            }
            if (object.lamp) {
                room.addLamp(lampOf(object));
                continue;
            }
            const auto loaded = cache.models.load(folder, object);
            placeModel(*loaded, object, room);
            out.models[modelKey(object)] = loaded;
        } catch (const std::exception& error) {
            out.problems.push_back(object.name + ": " + error.what());
        }
    }
    if (room.spawns().empty()) {
        room.addSpawn({});
    }
    if (baked != nullptr) {
        stagekit::bakeLight(room, baked->day, stagekit::bakeQuality(baked->bakeQuality));
    }
    out.solid = solidMesh(room);
    measureWaters(objects, out);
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

StageFiles exportFiles(const CustomStage& custom) {
    if (!custom.problems.empty()) {
        stagekit::fail("{}", custom.problems.front());
    }
    StageFiles out;
    for (auto& [name, data] : custom.stage.build()) {
        out[stageFolder(custom.stage.name()) + name] = std::move(data);
    }
    return out;
}

void setLayout(StageFiles& files, const Scene& scene) {
    stagekit::Bytes& room = files.at(stageFolder(scene.stage()) + std::string(kRoom));
    const auto built = stagekit::Archive::read(room);
    stagekit::Archive patched(built.root());
    for (const auto& [group, files] : built.folders()) {
        for (const auto& [member, data] : files) {
            patched.add(group, member, member == kLayout ? patchLayout(scene, kRoomFile) : data);
        }
    }
    room = patched.write();
}

}  // namespace stageforge
