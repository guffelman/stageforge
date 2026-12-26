#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "assets/loader.hpp"
#include "editor/document.hpp"
#include "scene/piece.hpp"

namespace stageforge {

struct PiecePaths {
    std::filesystem::path builtIn;
    std::filesystem::path pictures;
};

class PieceShelf {
public:
    PieceShelf(Loader& loader, const Document& document, PiecePaths paths);

    void openLibrary();
    void keep(Piece piece);
    void remove(const std::string& title) { library_.remove(title); }
    void place(const std::string& title, std::vector<stagekit::Placement> spots = {});
    void drawMissing();
    void noteDrawn() { ++drawn_; }

    [[nodiscard]] const PieceLibrary& library() const { return library_; }
    [[nodiscard]] std::optional<std::string> picture(const Piece& piece) const;
    [[nodiscard]] unsigned revision() const { return library_.revision() + drawn_; }

private:
    void draw(const Piece& piece);
    [[nodiscard]] std::filesystem::path pictureFile(const Piece& piece) const;

    Loader& loader_;
    const Document& document_;
    std::filesystem::path pictures_;
    PieceLibrary library_;
    unsigned drawn_ = 0;
};

}  // namespace stageforge
