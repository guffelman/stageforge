#include "assets/added_models.hpp"

#include <algorithm>
#include <format>
#include <set>

#include "assets/solid_mesh.hpp"
#include "stagekit/stage/hidden_faces.hpp"
#include "stagekit/stage/twin_room.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

stagekit::Room& twinOf(AddedModels& added, unsigned home, std::set<unsigned>& used) {
    const auto found = added.rooms.find(home);
    if (found != added.rooms.end()) {
        return found->second;
    }
    const unsigned id = *used.rbegin() + 1;
    if (id >= stagekit::kMaxRooms) {
        stagekit::fail("this stage has no space for models in another room");
    }
    used.insert(id);
    return added.rooms.emplace(home, stagekit::Room(id, home)).first->second;
}

}  // namespace

RoomNumbers roomNumbers(const Scene& scene) {
    RoomNumbers out;
    std::ranges::transform(scene.files(), std::back_inserter(out), &LayoutFile::room);
    return out;
}

AddedModels buildAdded(const std::filesystem::path& folder, const std::vector<Object>& objects,
                       const RoomNumbers& rooms, ModelCache& cache) {
    AddedModels out;
    out.times = modelTimes(folder, objects);
    std::set<unsigned> used{0};
    for (const auto& room : rooms) {
        used.insert(room.value_or(0));
    }
    for (const Object& object : objects) {
        try {
            const auto model = cache.load(folder, object);
            if (!object.isCreature()) {
                placeModel(*model, object, twinOf(out, rooms.at(object.file).value_or(0), used));
            }
            out.models[modelKey(object)] = model;
        } catch (const std::exception& error) {
            out.problems.push_back(object.name + ": " + error.what());
        }
    }
    for (const auto& [home, room] : out.rooms) {
        out.solids.emplace(home, solidMesh(room));
    }
    return out;
}

void addRooms(const AddedModels& added, const Scene& scene,
              std::map<std::string, stagekit::Bytes>& files) {
    if (!added.problems.empty()) {
        stagekit::fail("{}", added.problems.front());
    }
    if (added.rooms.empty()) {
        return;
    }
    const auto common =
        std::ranges::find(scene.files(), std::optional<unsigned>(), &LayoutFile::room);
    const stagekit::Stage stage(scene.stage(), scene.stage());
    std::vector<stagekit::TwinRoom> twins;
    for (const auto& [home, room] : added.rooms) {
        twins.push_back({room.id(), home});
        files[stagekit::roomArchive(scene.stage(), room.id()).substr(1)] = stage.roomArchive(room);
    }
    const std::string layout = common->archive.substr(1) + "/" + common->member;
    const auto [file, isNew] = files.try_emplace(layout, common->original);
    file->second = stagekit::addTwinRooms(file->second, twins);
}

}  // namespace stageforge
