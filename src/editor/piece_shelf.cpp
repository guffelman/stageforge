#include "editor/piece_shelf.hpp"

#include <utility>

#include "scene/level.hpp"
#include "stagekit/level/piece_file.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

constexpr std::string_view kPieces = "pieces of the game";
constexpr std::string_view kLibrary = "pieces.json";

}  // namespace

PieceShelf::PieceShelf(Loader& loader, const Document& document, PiecePaths paths)
    : loader_(loader),
      document_(document),
      pictures_(std::move(paths.pictures)),
      library_(paths.builtIn, document.project().root() / kLibrary) {}

void PieceShelf::openLibrary() { library_.openOwn(document_.project().root() / kLibrary); }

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

void PieceShelf::place(const std::string& title, std::vector<stagekit::Placement> spots) {
    const Piece& piece = library_.get(title);
    document_.requireOpen();
    const auto file = document_.folder() / "models" / (piece.fileName() + level::kPieceExtension);
    loader_.ask(kPieces, [piece, file, spots = std::move(spots)](const GameWork& work) {
        PieceMade made = work.pieces.make(piece, file);
        made.spots = spots;
        work.send(std::move(made));
    });
}

void PieceShelf::draw(const Piece& piece) {
    loader_.ask(kPieces, [piece, picture = pictureFile(piece)](const GameWork& work) {
        if (!std::filesystem::exists(picture)) {
            work.pieces.draw(piece, picture);
        }
        work.announce(PieceDrawn{});
    });
}

void PieceShelf::drawMissing() {
    if (!loader_.hasGame()) {
        return;
    }
    for (const auto* pieces : {&library_.own(), &library_.builtIn()}) {
        for (const Piece& piece : *pieces) {
            if (!picture(piece) && loader_.claim(pictureFile(piece).string())) {
                draw(piece);
            }
        }
    }
}

}  // namespace stageforge
