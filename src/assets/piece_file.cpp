#include "assets/piece_file.hpp"

#include "stagekit/formats/archive.hpp"

namespace stageforge {
namespace {

constexpr const char* kModel = "model.bmd";
constexpr const char* kSolid = "room.kcl";
constexpr const char* kSurfaces = "room.plc";

}  // namespace

stagekit::Bytes writePiece(const PieceData& piece) {
    stagekit::Archive out("piece");
    out.add("bmdp", kModel, piece.model.write());
    if (!piece.collision.triangles.empty()) {
        out.add("kcl", kSolid, piece.collision.writeKcl());
        out.add("plc", kSurfaces, piece.collision.surfaces.write(0));
    }
    return out.write();
}

PieceData readPiece(stagekit::ByteView data) {
    const auto in = stagekit::Archive::read(data);
    PieceData out{stagekit::Model::read(in.get(kModel)), {}};
    if (const stagekit::Bytes* solid = in.find(kSolid)) {
        out.collision = stagekit::Collision::readKcl(*solid, in.get(kSurfaces));
    }
    return out;
}

}  // namespace stageforge
