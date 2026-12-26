#include "assets/piece_source.hpp"

#include "scene/level.hpp"
#include "stagekit/level/game_stage.hpp"
#include "stagekit/preview/renderer.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

constexpr int kPictureWidth = 200;
constexpr int kPictureHeight = 120;

stagekit::Matrix toOrigin(const stagekit::Bounds& bounds) {
    const stagekit::Vec3 center = bounds.center();
    return stagekit::Placement{{-center.x, -bounds.low.y, -center.z}, {}}.matrix();
}

}  // namespace

const RoomParts& PieceSource::room(const std::string& stage, unsigned room) {
    if (stage != stage_) {
        places_ = roomOffsets(level::openStage(game_.disc(), stage));
        rooms_.clear();
        stage_ = stage;
    }
    const auto found = rooms_.find(room);
    if (found != rooms_.end()) {
        return found->second;
    }
    return rooms_.try_emplace(room, game_.room(stage, room), places_[room]).first->second;
}

void PieceSource::toggle(Piece& piece, const std::string& stage, unsigned number,
                         const PartId& part) {
    if (piece.stage != stage || piece.room != number) {
        piece = {.stage = stage, .room = number};
    }
    if (piece.parts.erase(part) == 0) {
        piece.parts.merge(room(stage, number).around(part));
    }
}

PiecePicked PieceSource::pick(const std::string& stage, const Ray& ray,
                              const std::set<unsigned>& rooms, Piece chosen) {
    Nearest<std::pair<unsigned, PartId>> nearest;
    for (const unsigned number : rooms) {
        const auto hit = room(stage, number).hit(ray);
        if (hit.value) {
            nearest.offer(hit.distance, {number, *hit.value});
        }
    }
    if (nearest.value) {
        const auto& [number, part] = *nearest.value;
        toggle(chosen, stage, number, part);
    }
    PiecePicked out{std::move(chosen), {}, {}};
    out.shown.key = kPieceKey;
    if (!out.piece.parts.empty()) {
        const RoomParts& source = room(stage, out.piece.room);
        out.shown.bodies.emplace_back().mesh.add(source.model(out.piece.parts, source.place()),
                                                 stagekit::Matrix{}, 0);
    }
    return out;
}

level::PieceData PieceSource::read(const Piece& piece) {
    const RoomParts& source = room(piece.stage, piece.room);
    const stagekit::Matrix place = toOrigin(source.bounds(piece.parts));
    return {source.model(piece.parts, place), source.collision(piece.parts, place)};
}

PieceMade PieceSource::make(const Piece& piece, const std::filesystem::path& file) {
    const level::PieceData data = read(piece);
    std::filesystem::create_directories(file.parent_path());
    stagekit::replaceFile(file, writePiece(data));
    const stagekit::Vec3 size = room(piece.stage, piece.room).bounds(piece.parts).size();
    return {piece.title, file, stagekit::length(size), !data.collision.triangles.empty()};
}

void PieceSource::draw(const Piece& piece, const std::filesystem::path& picture) {
    const stagekit::Model model =
        room(piece.stage, piece.room).model(piece.parts, stagekit::Matrix{});
    std::filesystem::create_directories(picture.parent_path());
    stagekit::preview::render(model, kPictureWidth, kPictureHeight).savePng(picture);
}

}  // namespace stageforge
