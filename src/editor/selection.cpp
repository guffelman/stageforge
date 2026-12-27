#include "editor/selection.hpp"

namespace stageforge {

void Selection::set(std::optional<ObjectId> id) {
    ids_.clear();
    if (id) {
        ids_.insert(*id);
        onPick_();
    }
    last_ = id;
}

void Selection::set(const std::vector<ObjectId>& ids) {
    clear();
    add(ids);
}

void Selection::add(const std::vector<ObjectId>& ids) {
    ids_.insert(ids.begin(), ids.end());
    if (!ids.empty()) {
        last_ = ids.back();
        onPick_();
    }
}

void Selection::toggle(const std::vector<ObjectId>& ids) {
    if (!ids_.contains(ids.back())) {
        add(ids);
        return;
    }
    for (const ObjectId id : ids) {
        ids_.erase(id);
    }
    if (last_ && !ids_.contains(*last_)) {
        last_ = ids_.empty() ? std::nullopt : std::optional(*ids_.rbegin());
    }
}

const Object* Selection::object() const {
    const Object* found = last_ ? scene_.find(*last_) : nullptr;
    for (auto id = ids_.begin(); found == nullptr && id != ids_.end(); ++id) {
        found = scene_.find(*id);
    }
    return found;
}

std::vector<const Object*> Selection::objects() const {
    const Object* first = object();
    if (first == nullptr) {
        return {};
    }
    std::vector<const Object*> out{first};
    for (const ObjectId id : ids_) {
        if (const Object* found = scene_.find(id); found != nullptr && found != first) {
            out.push_back(found);
        }
    }
    return out;
}

const Object* Selection::only() const { return objects().size() == 1 ? object() : nullptr; }

const ActorModel* Selection::model() const {
    const Object* selected = only();
    return selected != nullptr && !selected->isModel() ? actorModels_.find(*selected) : nullptr;
}

std::string Selection::modelKey() const {
    const ActorModel* actor = model();
    return actor != nullptr ? actor->key : std::string();
}

}  // namespace stageforge
