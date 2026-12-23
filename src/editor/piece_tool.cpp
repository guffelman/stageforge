#include "editor/piece_tool.hpp"

#include "stagekit/utility/error.hpp"

namespace stageforge {

void PieceTool::press(const Pointer& pointer) {
    if (document_.isCustom()) {
        stagekit::fail("open one of the game's stages to pick a piece from it");
    }
    loader_.pickPiece(pointer.ray, view_.rooms().shown(), choice_);
}

void PieceTool::reset() {
    choice_ = std::make_shared<Piece>();
    chosen_ = {};
    view_.showPiece(std::nullopt);
}

void PieceTool::show(const PiecePicked& picked) {
    if (picked.choice != choice_) {
        return;
    }
    chosen_ = picked.piece;
    view_.showPiece(chosen_.parts.empty() ? std::nullopt : std::optional(chosen_.room));
}

void PieceTool::keep(const std::string& title) {
    if (chosen_.parts.empty() || title.empty()) {
        stagekit::fail("click something in the stage and give it a name first");
    }
    Piece piece = chosen_;
    piece.title = title;
    shelf_.keep(std::move(piece));
    reset();
}

}  // namespace stageforge
