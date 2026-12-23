#pragma once

#include <memory>
#include <string>

#include "assets/loader.hpp"
#include "editor/document.hpp"
#include "editor/piece_shelf.hpp"
#include "editor/pointer_tool.hpp"
#include "editor/scene_view.hpp"

namespace stageforge {

class PieceTool final : public IPointerTool {
public:
    PieceTool(Loader& loader, const Document& document, SceneView& view, PieceShelf& shelf)
        : loader_(loader), document_(document), view_(view), shelf_(shelf) {}

    void press(const Pointer& pointer) override;
    void reset() override;

    void show(const PiecePicked& picked);
    void keep(const std::string& title);
    [[nodiscard]] const Piece& chosen() const { return chosen_; }

private:
    Loader& loader_;
    const Document& document_;
    SceneView& view_;
    PieceShelf& shelf_;
    std::shared_ptr<Piece> choice_ = std::make_shared<Piece>();
    Piece chosen_;
};

}  // namespace stageforge
