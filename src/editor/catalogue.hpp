#pragma once

#include <string>
#include <vector>

#include "courage/level/swaps.hpp"
#include "scene/actor_catalogue.hpp"
#include "scene/level.hpp"
#include "scene/place.hpp"

namespace stageforge {

class Catalogue {
public:
    void setStages(std::vector<std::string> names);
    void setPlaces(std::vector<PlaceEntry> places);
    void setCustomStages(std::vector<std::string> names);
    void setActors(std::vector<ActorEntry> actors);
    void setModels(std::vector<GameFile> files);
    void setSounds(std::vector<std::string> names);

    [[nodiscard]] const std::vector<std::string>& stages() const { return stages_; }
    [[nodiscard]] const std::vector<PlaceEntry>& places() const { return places_; }
    [[nodiscard]] const std::vector<std::string>& customStages() const { return customStages_; }
    [[nodiscard]] const std::vector<ActorEntry>& actors() const { return actors_; }
    [[nodiscard]] const std::vector<GameFile>& models() const { return models_; }
    [[nodiscard]] const std::vector<std::string>& sounds() const { return sounds_; }
    [[nodiscard]] const Object& actor(const std::string& name) const;
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    std::vector<std::string> stages_;
    std::vector<PlaceEntry> places_;
    std::vector<std::string> customStages_;
    std::vector<ActorEntry> actors_;
    std::vector<GameFile> models_;
    std::vector<std::string> sounds_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
