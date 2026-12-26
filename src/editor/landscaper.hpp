#pragma once

#include <string>
#include <variant>

#include "assets/loader.hpp"
#include "editor/document.hpp"
#include "editor/piece_shelf.hpp"
#include "scene/landscape.hpp"
#include "scene/planting.hpp"

namespace stageforge {

struct ReadyPlant {
    std::string name;
};
struct PiecePlant {
    std::string title;
};
using PlantChoice = std::variant<ReadyPlant, PiecePlant>;

class Landscaper {
public:
    Landscaper(Loader& loader, Document& document, PieceShelf& shelf)
        : loader_(loader), document_(document), shelf_(shelf) {}

    void shape(const Landscape& landscape, bool preview);
    void plant(const PlantChoice& choice, Planting planting);
    void clear(const PlantChoice& choice);

private:
    [[nodiscard]] std::vector<const Object*> planted(const PlantChoice& choice) const;

    Loader& loader_;
    Document& document_;
    PieceShelf& shelf_;
};

}  // namespace stageforge
