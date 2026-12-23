#include "scene/surface_kind.hpp"

namespace stageforge {
namespace {

constexpr float kFloorNormal = 0.5F;
constexpr float kRoofNormal = -0.8F;
constexpr unsigned kGroundShift = 19;
constexpr unsigned kGroundMask = 0x1F;
constexpr unsigned kFallGround = 4;
constexpr unsigned kFogGround = 9;
constexpr unsigned kSinkGround = 10;

}  // namespace

SurfaceKind surfaceKind(const stagekit::Surface& surface, float normalY, bool hidden) {
    const unsigned ground = surface.codes[1] >> kGroundShift & kGroundMask;
    if (surface.water) {
        return SurfaceKind::Water;
    }
    if (ground == kFallGround || ground == kFogGround || ground == kSinkGround) {
        return SurfaceKind::Void;
    }
    if (surface.exit() != stagekit::kNoExit) {
        return SurfaceKind::Exit;
    }
    if (surface.passes(stagekit::PassFlag::Link)) {
        return SurfaceKind::Passable;
    }
    if (normalY >= kFloorNormal) {
        return SurfaceKind::Floor;
    }
    return hidden && normalY > kRoofNormal ? SurfaceKind::HiddenWall : SurfaceKind::Wall;
}

}  // namespace stageforge
