#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <set>
#include <string>

#include "assets/actor_models.hpp"
#include "assets/room_parts.hpp"
#include "scene/level.hpp"
#include "stagekit/level/piece_file.hpp"

namespace stageforge {

inline constexpr const char* kPieceKey = "piece:chosen";

struct PiecePicked {
    Piece piece;
    ActorData shown;
    std::shared_ptr<const Piece> choice;
};

struct PieceMade {
    std::string title;
    std::filesystem::path file;
    float size = 0;
    bool solid = true;
    std::vector<stagekit::Placement> spots{};
};

class PieceSource {
public:
    explicit PieceSource(stagekit::GameData& game) : game_(game) {}

    [[nodiscard]] PiecePicked pick(const std::string& stage, const Ray& ray,
                                   const std::set<unsigned>& rooms, Piece chosen);
    [[nodiscard]] level::PieceData read(const Piece& piece);
    [[nodiscard]] PieceMade make(const Piece& piece, const std::filesystem::path& file);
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
