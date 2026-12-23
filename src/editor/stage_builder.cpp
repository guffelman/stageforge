#include "editor/stage_builder.hpp"

#include <algorithm>

#include "assets/land_file.hpp"

namespace stageforge {

void StageBuilder::clear() {
    stage_.reset();
    times_.clear();
}

void StageBuilder::setStage(const std::filesystem::path& folder, const StageBuilt& built) {
    folder_ = folder;
    stage_ = built.stage;
    if (built.scene) {
        built_ = ownObjects();
    }
    readTimes();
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

void StageBuilder::readTimes() {
    times_.clear();
    for (const Object& object : ownObjects()) {
        if (object.isModel()) {
            const std::filesystem::path file =
                folder_ / (object.land ? kPaintsFile : std::string_view(object.model));
            times_[file] = fileTime(file);
        }
    }
}

void StageBuilder::rebuild() {
    built_ = ownObjects();
    loader_.rebuild(folder_, built_);
    readTimes();
}

void StageBuilder::rebuildIfChanged() {
    if (stage_ && ownObjects() != built_) {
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

void StageBuilder::save() const { writeOwnObjects(folder_, ownObjects()); }

std::map<std::string, stagekit::Bytes> StageBuilder::files() {
    return exportFiles(buildStage(folder_, ownObjects(), cache_), scene_);
}

}  // namespace stageforge
