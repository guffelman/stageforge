#include "scene/history.hpp"

namespace stageforge {
namespace {

void settle(std::vector<Object>& objects) {
    std::erase_if(objects, [](const Object& object) { return object.onlyInGame; });
    for (Object& object : objects) {
        object = object.asSaved();
    }
}

}  // namespace

bool History::apply(Scene& scene, Change change) {
    if (change.before == change.after) {
        return false;
    }
    if (saved_ && *saved_ > done_) {
        saved_.reset();
    }
    changes_.resize(done_);
    scene.replace(change.before, change.after);
    changes_.push_back(std::move(change));
    ++done_;
    return true;
}

void History::leaveGame() {
    for (Change& change : changes_) {
        settle(change.before);
        settle(change.after);
    }
}

bool History::undo(Scene& scene) {
    if (!canUndo()) {
        return false;
    }
    const Change& change = changes_[--done_];
    scene.replace(change.after, change.before);
    return true;
}

bool History::redo(Scene& scene) {
    if (!canRedo()) {
        return false;
    }
    const Change& change = changes_[done_++];
    scene.replace(change.before, change.after);
    return true;
}

}  // namespace stageforge
