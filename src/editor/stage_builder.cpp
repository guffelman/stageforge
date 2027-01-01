#include "editor/stage_builder.hpp"

#include <algorithm>
#include <chrono>
#include <functional>
#include <utility>

#include "courage/level/stage_edits.hpp"
#include "courage/level/stage_file.hpp"
#include "courage/level/stage_files.hpp"
#include "scene/level.hpp"

namespace stageforge {

void StageBuilder::clear() {
    stage_.reset();
    problems_.clear();
    inGameStage_ = false;
    built_.clear();
    drafted_.clear();
    times_.clear();
    finished_ = {};
    isStale_ = false;
    isRemade_ = false;
}

void StageBuilder::setStage(const std::filesystem::path& folder, const StageBuilt& built) {
    folder_ = folder;
    stage_ = built.stage;
    problems_ = built.stage->problems;
    problems_.insert(problems_.end(), built.stage->notes.begin(), built.stage->notes.end());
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
        isStale_ = true;
    }
}

StageBuilder::Finished StageBuilder::make(const std::filesystem::path& folder,
                                          std::vector<Object> objects, level::StageCache& cache) {
    level::FileTimes times = modelTimes(folder, objects);
    level::StageFiles files = playFiles(folder, objects, cache);
    return {std::move(objects), std::move(times), std::move(files)};
}

void StageBuilder::remake() {
    if (making_.valid()) {
        if (making_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
            return;
        }
        Finished made = making_.get();
        if (makingFolder_ == folder_ && stage_) {
            finished_ = std::move(made);
            isRemade_ = true;
            ++remakes_;
        }
    }
    if (!std::exchange(isStale_, false)) {
        return;
    }
    if (inGameStage_) {
        isRemade_ = true;
        ++remakes_;
        return;
    }
    makingFolder_ = folder_;
    making_ = std::async(std::launch::async, make, folder_, ownObjects(scene_),
                         std::ref(loader_.cache()));
}

void StageBuilder::finishRemake() const {
    if (making_.valid()) {
        making_.wait();
    }
}

level::StageFiles StageBuilder::remade(const Scene& saved) {
    if (inGameStage_) {
        return files(saved);
    }
    level::StageFiles out = finished_.files;
    setLayout(out, saved);
    return out;
}

Writer StageBuilder::writer() const {
    if (inGameStage_) {
        return [scene = scene_](const std::filesystem::path& folder) {
            writeAddedModels(folder, ownObjects(scene), scene);
        };
    }
    return [objects = ownObjects(scene_)](const std::filesystem::path& folder) {
        writeOwnObjects(folder, objects);
    };
}

void StageBuilder::finish() {
    std::vector<Object> objects = ownObjects(scene_);
    const level::FileTimes times = modelTimes(folder_, objects);
    if (finished_.files.empty() || objects != finished_.objects || times != finished_.times) {
        finished_ = make(folder_, std::move(objects), loader_.cache());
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
