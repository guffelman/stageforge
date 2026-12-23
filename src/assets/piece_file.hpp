#pragma once

#include "stagekit/formats/collision.hpp"
#include "stagekit/formats/model.hpp"

namespace stageforge {

inline constexpr const char* kPieceExtension = ".arc";

struct PieceData {
    stagekit::Model model;
    stagekit::Collision collision;
};

[[nodiscard]] stagekit::Bytes writePiece(const PieceData& piece);
[[nodiscard]] PieceData readPiece(stagekit::ByteView data);

}  // namespace stageforge
