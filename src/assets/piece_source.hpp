#pragma once

#include <filesystem>
#include <map>
#include <set>
#include <string>

#include "assets/actor_models.hpp"
#include "assets/room_parts.hpp"

namespace stageforge {

inline constexpr const char* kPieceKey = "piece:chosen";

struct PiecePicked {
    Piece piece;
    ActorData shown;
};

class PieceSource {
public:
    explicit PieceSource(stagekit::GameData& game) : game_(game) {}

    [[nodiscard]] PiecePicked pick(const std::string& stage, const Ray& ray,
                                   const std::set<unsigned>& rooms, Piece chosen);
    [[nodiscard]] stagekit::Bytes archive(const Piece& piece);
    void draw(const Piece& piece, const std::filesystem::path& picture);

private:
    void toggle(Piece& piece, const std::string& stage, unsigned number, const PartId& part);
    [[nodiscard]] const RoomParts& room(const std::string& stage, unsigned room);

    stagekit::GameData& game_;
    std::string stage_;
    std::map<unsigned, stagekit::Placement> places_;
    std::map<unsigned, RoomParts> rooms_;
};

}  // namespace stageforge
