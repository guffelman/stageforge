#include "editor/object_seeker.hpp"

#include <utility>

namespace stageforge {

void ObjectSeeker::update(const Travel& travel) {
    if (!sought_ || travel.target()) {
        return;
    }
    const WorldStream& world = objects_.stream();
    if (const auto found = world.find(sought_->region, sought_->id)) {
        const Sought sought = *std::exchange(sought_, std::nullopt);
        const ObjectId id = objects_.take(*found);
        selection_.set(objects_.partsOf(id, sought.whole));
        return;
    }
    if (const auto now = world.progress(); now.regions >= now.wanted) {
        sought_.reset();
    }
}

}  // namespace stageforge
