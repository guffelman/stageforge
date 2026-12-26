#include "editor/stage_builder.hpp"

#include <algorithm>

#include "scene/level.hpp"
#include "stagekit/level/stage_edits.hpp"
#include "stagekit/level/stage_file.hpp"
#include "stagekit/level/stage_files.hpp"

namespace stageforge {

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
        const auto now = stagekit::fileTime(entry.first);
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
    level::FileTimes times = modelTimes(folder_, objects);
    if (finished_.files.empty() || objects != finished_.objects || times != finished_.times) {
        level::StageFiles files = playFiles(folder_, objects, loader_.cache());
        finished_ = {std::move(objects), std::move(times), std::move(files)};
    }
}

level::StageFiles StageBuilder::files(const Scene& saved) {
    if (!inGameStage_) {
        finish();
        level::StageFiles out = finished_.files;
        setLayout(out, saved);
        return out;
    }
    auto out = level::exportLayouts(saved);
    const std::vector<Object> objects = ownObjects(scene_);
    addRooms(buildAdded(folder_, objects, roomNumbers(saved), loader_.cache().models), saved, out);
    addCreatures(folder_, objects, loader_.cache().creatures, out);
    return out;
}

}  // namespace stageforge
