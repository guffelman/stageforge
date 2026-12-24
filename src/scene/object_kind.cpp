#include "scene/object_kind.hpp"

#include <algorithm>
#include <utility>

#include "scene/exits.hpp"

namespace stageforge {
namespace {

constexpr std::array<std::pair<std::string_view, ObjectKind>, 11> kLists{{
    {kSpawnList, ObjectKind::Spawn},
    {kModelList, ObjectKind::Model},
    {kExitList, ObjectKind::NumberedExit},
    {kLightList, ObjectKind::Light},
    {kRoomPointList, ObjectKind::PathPoint},
    {kStagePointList, ObjectKind::PathPoint},
    {"TRE", ObjectKind::Chest},
    {"Doo", ObjectKind::Door},
    {"TGDR", ObjectKind::Door},
    {"SCO", ObjectKind::Area},
    {"TGSC", ObjectKind::Area},
}};

}  // namespace

ObjectKind kindOf(const Object& object) {
    if (isExitBox(object) || isExitHole(object)) {
        return ObjectKind::Exit;
    }
    const auto found = std::ranges::find_if(
        kLists, [&](const auto& list) { return object.tag.starts_with(list.first); });
    return found != kLists.end() ? found->second : ObjectKind::Actor;
}

}  // namespace stageforge
