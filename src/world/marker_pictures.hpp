#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "scene/place.hpp"
#include "world/marker_list.hpp"
#include "world/picture_shelf.hpp"

namespace stageforge {

class MarkerPictures {
public:
    explicit MarkerPictures(PictureShelf& shelf) : shelf_(shelf) {}

    void open(std::shared_ptr<const OpenPlace> place) { place_ = std::move(place); }
    void close() { place_.reset(); }
    void want(const MarkerList& list, const std::vector<MarkerId>& shown);

    [[nodiscard]] std::optional<std::string> ofKind(const MarkerList& list, std::size_t kind);
    [[nodiscard]] std::optional<std::string> ofMarker(const MarkerList& list, MarkerId marker);

private:
    [[nodiscard]] std::string fileOf(const std::string& owner) const;
    [[nodiscard]] std::optional<std::string> ready(const std::string& owner);

    PictureShelf& shelf_;
    std::shared_ptr<const OpenPlace> place_;
};

}  // namespace stageforge
