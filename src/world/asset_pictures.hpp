#pragma once

#include <memory>
#include <string>
#include <vector>

#include "world/picture_shelf.hpp"
#include "world/world_catalogue.hpp"

namespace stageforge {

class AssetPictures {
public:
    AssetPictures(PictureShelf& shelf, const WorldCatalogue& catalogue)
        : shelf_(shelf), catalogue_(catalogue) {}

    void look(const std::vector<EntryId>& nearestFirst);
    [[nodiscard]] std::string fileOf(EntryId entry) const;
    [[nodiscard]] PictureShelf::State state(EntryId entry) const {
        return shelf_.state(fileOf(entry));
    }

private:
    PictureShelf& shelf_;
    const WorldCatalogue& catalogue_;
};

[[nodiscard]] stagekit::Image paintAsset(const stagekit::IWorlds& worlds, const std::string& model);

}  // namespace stageforge
