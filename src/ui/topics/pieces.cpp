#include "ui/topics/topics.hpp"

#include <format>

#include "ui/ui_assets.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

json piecesMessage(const PieceShelf& shelf) {
    json pieces = json::array();
    const auto add = [&](const std::vector<Piece>& from, bool own) {
        for (const Piece& piece : from) {
            const auto picture = shelf.picture(piece);
            pieces.push_back(
                {{"title", piece.title},
                 {"stage", piece.stage},
                 {"own", own},
                 {"picture",
                  picture ? json(std::format("{}/{}", kPiecePictures, *picture)) : json(nullptr)}});
        }
    };
    add(shelf.library().own(), true);
    add(shelf.library().builtIn(), false);
    return {{"type", "pieces"}, {"pieces", std::move(pieces)}};
}

}  // namespace

void addPieces(const UiPorts& ui, Editor& editor) {
    ui.commands.add("keepPiece", [&](const json& in) {
        const auto title = in.at("title").get<std::string>();
        editor.pieceTool().keep(title);
        ui.feed.say("Kept " + title + ". It is under Pieces, ready for your own stages");
    });
    ui.commands.add("clearPiece", [&](const json&) { editor.pieceTool().reset(); });
    ui.commands.add("addPiece", [&](const json& in) {
        editor.shelf().place(in.at("title").get<std::string>());
    });
    ui.commands.add("removePiece", [&](const json& in) {
        editor.shelf().remove(in.at("title").get<std::string>());
    });
    ui.feed.watch([&] { return editor.shelf().revision(); },
                  [&] { return piecesMessage(editor.shelf()); });
}

}  // namespace stageforge
