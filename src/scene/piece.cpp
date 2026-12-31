#include "scene/piece.hpp"

#include <algorithm>
#include <cstdint>
#include <format>
#include <nlohmann/json.hpp>
#include <utility>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_numbers.hpp"
#include "stagekit/utility/json_text.hpp"
#include "stagekit/utility/project_paths.hpp"
#include "utility/hash.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

json toJson(const Piece& piece) {
    json parts = json::array();
    for (const auto& [slot, part] : piece.parts) {
        parts.push_back({slot, part});
    }
    return {{"title", piece.title},
            {"stage", piece.stage},
            {"room", piece.room},
            {"parts", std::move(parts)}};
}

std::vector<Piece> readPieces(const fs::path& file) {
    std::vector<Piece> out;
    if (!fs::exists(file)) {
        return out;
    }
    for (const json& item : stagekit::parseJson(stagekit::readText(file))) {
        Piece& piece = out.emplace_back();
        piece.title = item.at("title").get<std::string>();
        piece.stage = item.at("stage").get<std::string>();
        piece.room = stagekit::checkedNumber<unsigned>(item.at("room"));
        for (const auto& [slot, part] :
             item.at("parts").get<std::vector<std::pair<unsigned, std::size_t>>>()) {
            piece.parts.insert({slot, part});
        }
    }
    return out;
}

}  // namespace

std::string Piece::fileName() const {
    return std::format("{}_{:016x}", stagekit::plainName(title, "piece"),
                       Hash().add(toJson({{}, stage, room, parts}).dump()).value());
}

PieceLibrary::PieceLibrary(const fs::path& builtIn, fs::path own) : builtIn_(readPieces(builtIn)) {
    openOwn(std::move(own));
}

void PieceLibrary::openOwn(fs::path file) {
    file_ = std::move(file);
    own_.clear();
    problem_.clear();
    ++revision_;
    try {
        own_ = readPieces(file_);
    } catch (const std::exception& error) {
        problem_ = std::format("{} could not be read: {}", file_.string(), error.what());
    }
}

const Piece* PieceLibrary::find(const std::string& title) const {
    for (const auto* pieces : {&own_, &builtIn_}) {
        const auto found = std::ranges::find(*pieces, title, &Piece::title);
        if (found != pieces->end()) {
            return &*found;
        }
    }
    return nullptr;
}

const Piece& PieceLibrary::get(const std::string& title) const {
    const Piece* piece = find(title);
    if (piece == nullptr) {
        stagekit::fail("there is no piece called {}", title);
    }
    return *piece;
}

void PieceLibrary::keep(Piece piece) {
    requireReadable();
    const std::string title = piece.title;
    for (int number = 2; find(piece.title) != nullptr; ++number) {
        piece.title = std::format("{} {}", title, number);
    }
    own_.push_back(std::move(piece));
    save();
}

void PieceLibrary::remove(const std::string& title) {
    requireReadable();
    std::erase_if(own_, [&](const Piece& piece) { return piece.title == title; });
    save();
}

void PieceLibrary::requireReadable() const {
    if (!problem_.empty()) {
        stagekit::fail("{}, and saving would replace it", problem_);
    }
}

void PieceLibrary::save() {
    json out = json::array();
    for (const Piece& piece : own_) {
        out.push_back(toJson(piece));
    }
    stagekit::replaceText(file_, out.dump() + "\n");
    ++revision_;
}

}  // namespace stageforge
