#include "editor/stage_builder.hpp"

#include <algorithm>

#include "assets/stage_file.hpp"
#include "scene/stage_edits.hpp"

namespace stageforge {

void StageBuilder::clear() {
    stage_.reset();
    inGameStage_ = false;
    built_.clear();
    times_.clear();
}

void StageBuilder::setStage(const std::filesystem::path& folder, const StageBuilt& built) {
    folder_ = folder;
    stage_ = built.stage;
    if (built.scene) {
        built_ = ownObjects();
        times_ = built.stage->times;
    }
}

void StageBuilder::setGameStage(const std::filesystem::path& folder) {
    clear();
    folder_ = folder;
    inGameStage_ = true;
}

std::vector<Object> StageBuilder::ownObjects() const {
    std::vector<Object> out;
    for (const auto& [id, object] : scene_.objects()) {
        if (object.isOwn()) {
            out.push_back(object);
        }
    }
    return out;
}

void StageBuilder::rebuild() {
    built_ = ownObjects();
    times_ = modelTimes(folder_, built_);
    if (inGameStage_) {
        loader_.buildAdded(folder_, built_, roomNumbers(scene_));
    } else {
        loader_.rebuild(folder_, built_);
    }
}

void StageBuilder::rebuildIfChanged() {
    if ((stage_ || inGameStage_) && ownObjects() != built_) {
        rebuild();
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
        writeAddedModels(folder_, ownObjects(), scene_);
    } else {
        writeOwnObjects(folder_, ownObjects());
    }
}

std::map<std::string, stagekit::Bytes> StageBuilder::files(const Scene& saved) {
    if (!inGameStage_) {
        return exportFiles(buildStage(folder_, ownObjects(), cache_), saved);
    }
    auto out = exportLayouts(saved);
    addRooms(buildAdded(folder_, ownObjects(), roomNumbers(saved), cache_.models), saved, out);
    return out;
}

}  // namespace stageforge
