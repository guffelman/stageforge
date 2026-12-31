#include "editor/catalogue.hpp"

#include <algorithm>
#include <utility>

#include "stagekit/utility/error.hpp"

namespace stageforge {

void Catalogue::setStages(std::vector<std::string> names) {
    stages_ = std::move(names);
    ++revision_;
}

void Catalogue::setPlaces(std::vector<PlaceEntry> places) {
    places_ = std::move(places);
    ++revision_;
}

void Catalogue::setCustomStages(std::vector<std::string> names) {
    customStages_ = std::move(names);
    ++revision_;
}

void Catalogue::setActors(std::vector<ActorEntry> actors) {
    actors_ = std::move(actors);
    ++revision_;
}

void Catalogue::setModels(std::vector<GameFile> files) {
    models_ = std::move(files);
    ++revision_;
}

void Catalogue::setSounds(std::vector<std::string> names) {
    sounds_ = std::move(names);
    ++revision_;
}

const Object& Catalogue::actor(const std::string& name) const {
    const auto found = std::ranges::find_if(
        actors_, [&](const ActorEntry& entry) { return entry.sample.name == name; });
    if (found == actors_.end()) {
        stagekit::fail("the game places no actor named {}", name);
    }
    return found->sample;
}

}  // namespace stageforge
