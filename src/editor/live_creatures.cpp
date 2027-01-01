#include "editor/live_creatures.hpp"

#include <algorithm>

namespace stageforge {

void moveCreatures(std::map<ObjectId, Object>& loaded, const Scene& saved) {
    for (auto& [id, object] : loaded) {
        const Object* const now = saved.find(id);
        if (object.isCreature() && now != nullptr && now->isCreature()) {
            object = *now;
        }
    }
}

void LiveCreatures::begin(const std::map<ObjectId, Object>& loaded) {
    entries_.clear();
    note(loaded);
}

void LiveCreatures::note(const std::map<ObjectId, Object>& loaded) {
    for (const auto& [id, object] : loaded) {
        if (object.isCreature()) {
            entries_[id].placed = object;
        }
    }
}

bool LiveCreatures::claim(const stagekit::LiveActor& actor) {
    const auto found = std::ranges::find_if(entries_, [&](const auto& item) {
        return item.second.live == actor.id || actor.startsAt(item.second.placed.position);
    });
    if (found == entries_.end()) {
        return false;
    }
    found->second.live = actor.id;
    return true;
}

void LiveCreatures::show() const {
    const auto& poses = link_.game().poses;
    for (const auto& [id, entry] : entries_) {
        const auto pose = poses.find(entry.live);
        if (pose != poses.end() && isUnchanged(entry)) {
            editor_.show(id, pose->second);
        } else {
            editor_.stopPose(id);
        }
    }
}

std::uint32_t LiveCreatures::liveId(ObjectId id) const {
    const auto found = entries_.find(id);
    return found == entries_.end() ? 0 : found->second.live;
}

std::set<ObjectId> LiveCreatures::hidden() const {
    std::set<ObjectId> out;
    for (const auto& [id, entry] : entries_) {
        const auto& actors = link_.game().actors;
        const auto actor = std::ranges::find(actors, entry.live, &stagekit::LiveActor::id);
        if (actor == actors.end() && isUnchanged(entry)) {
            out.insert(id);
        }
    }
    return out;
}

bool LiveCreatures::isUnchanged(const Entry& entry) const {
    const Object* object = editor_.scene().find(entry.placed.id);
    return object != nullptr && *object == entry.placed;
}

}  // namespace stageforge
