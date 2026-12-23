#include "editor/piece_shelf.hpp"

#include <utility>

#include "assets/piece_file.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {

PieceShelf::PieceShelf(Loader& loader, const Document& document, PiecePaths paths)
    : loader_(loader),
      document_(document),
      pictures_(std::move(paths.pictures)),
      library_(paths.builtIn, document.projects().root() / "pieces.json") {}

std::filesystem::path PieceShelf::pictureFile(const Piece& piece) const {
    return pictures_ / (piece.fileName() + ".png");
}

std::optional<std::string> PieceShelf::picture(const Piece& piece) const {
    const std::filesystem::path file = pictureFile(piece);
    return std::filesystem::exists(file) ? std::optional(file.filename().string()) : std::nullopt;
}

void PieceShelf::keep(Piece piece) {
    library_.keep(std::move(piece));
    drawMissing();
}

void PieceShelf::place(const std::string& title) {
    const Piece& piece = library_.get(title);
    if (!document_.isCustom()) {
        stagekit::fail("make a new stage first, then add {} to it", title);
    }
    loader_.makePiece(piece, document_.folder() / "models" / (piece.fileName() + kPieceExtension));
}

void PieceShelf::drawMissing() {
    if (!loader_.hasGame()) {
        return;
    }
    for (const auto* pieces : {&library_.own(), &library_.builtIn()}) {
        for (const Piece& piece : *pieces) {
            if (!picture(piece) && loader_.claim(pictureFile(piece).string())) {
                loader_.drawPiece(piece, pictureFile(piece));
            }
        }
    }
}

}  // namespace stageforge
