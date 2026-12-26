#include "editor/stage_builder.hpp"

#include <algorithm>

#include "assets/stage_file.hpp"
#include "scene/room_plan.hpp"
#include "scene/stage_edits.hpp"

namespace stageforge {
namespace {

std::vector<Object> ownObjects(const Scene& scene) {
    std::vector<Object> out;
    for (const auto& [id, object] : scene.objects()) {
        if (object.isOwn()) {
            out.push_back(object);
            if (object.plan) {
                out.back().plan->doorways = doorwaysOf(object, scene);
            }
        }
    }
    return out;
}

StageFiles playFiles(const std::filesystem::path& folder, const std::vector<Object>& objects,
                     StageCache& cache) {
    StageFiles out = exportFiles(buildStage(folder, objects, cache, StageUse::Play));
    addCreatures(folder, objects, cache.creatures, out);
    return out;
}

}  // namespace

std::optional<StageFiles> buildClosedStage(const std::filesystem::path& folder, StageCache& cache) {
    const std::vector<Object> models = readOwnObjects(folder);
    Scene scene = makeScene(buildStage(folder, models, cache), models);
    const StageEdits edits = readStageEdits(scene, folder / kStageEditsFile);
    if (!edits.swaps.empty()) {
        return std::nullopt;
    }
    scene.replace(edits.change.before, edits.change.after);
    StageFiles out = playFiles(folder, ownObjects(scene), cache);
    setLayout(out, scene);
    return out;
}

void StageBuilder::clear() {
    stage_.reset();
    inGameStage_ = false;
    built_.clear();
    drafted_.clear();
    times_.clear();
    finished_ = {};
}

void StageBuilder::setStage(const std::filesystem::path& folder, const StageBuilt& built) {
    folder_ = folder;
    stage_ = built.stage;
    if (built.scene) {
        built_ = ownObjects(scene_);
        times_ = built.stage->times;
    }
}

void StageBuilder::setGameStage(const std::filesystem::path& folder) {
    clear();
    folder_ = folder;
    inGameStage_ = true;
}

void StageBuilder::rebuild() {
    built_ = ownObjects(scene_);
    times_ = modelTimes(folder_, built_);
    if (inGameStage_) {
        loader_.buildAdded(folder_, built_, roomNumbers(scene_));
    } else {
        loader_.rebuild(folder_, built_);
    }
}

void StageBuilder::rebuildIfChanged() {
    if ((stage_ || inGameStage_) && ownObjects(scene_) != built_) {
        rebuild();
    }
}

void StageBuilder::draftRooms() {
    std::vector<Object> rooms = ownObjects(scene_);
    std::erase_if(rooms, [](const Object& object) { return !object.plan; });
    if (rooms != drafted_) {
        drafted_ = std::move(rooms);
        loader_.draftModels(folder_, drafted_);
    }
}

void StageBuilder::watch() {
    const bool changed = std::ranges::any_of(times_, [](const auto& entry) {
        const auto now = fileTime(entry.first);
        return now && now != entry.second;
    });
    if (changed) {
        rebuild();
    }
}

void StageBuilder::save() const {
    if (inGameStage_) {
        writeAddedModels(folder_, ownObjects(scene_), scene_);
    } else {
        writeOwnObjects(folder_, ownObjects(scene_));
    }
}

void StageBuilder::finish() {
    std::vector<Object> objects = ownObjects(scene_);
    FileTimes times = modelTimes(folder_, objects);
    if (finished_.files.empty() || objects != finished_.objects || times != finished_.times) {
        StageFiles files = playFiles(folder_, objects, loader_.cache());
        finished_ = {std::move(objects), std::move(times), std::move(files)};
    }
}

StageFiles StageBuilder::files(const Scene& saved) {
    if (!inGameStage_) {
        finish();
        StageFiles out = finished_.files;
        setLayout(out, saved);
        return out;
    }
    auto out = exportLayouts(saved);
    const std::vector<Object> objects = ownObjects(scene_);
    addRooms(buildAdded(folder_, objects, roomNumbers(saved), loader_.cache().models), saved, out);
    addCreatures(folder_, objects, loader_.cache().creatures, out);
    return out;
}

}  // namespace stageforge
