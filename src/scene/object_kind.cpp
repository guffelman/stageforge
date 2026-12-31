#include "scene/object_kind.hpp"

#include <algorithm>
#include <utility>

#include "courage/level/exits.hpp"
#include "scene/level.hpp"

namespace stageforge {
namespace {

constexpr std::array<std::pair<std::string_view, ObjectKind>, 13> kLists{{
    {level::kSpawnList, ObjectKind::Spawn},
    {level::kModelList, ObjectKind::Model},
    {level::kExitList, ObjectKind::NumberedExit},
    {level::kLightList, ObjectKind::Light},
    {level::kLampList, ObjectKind::Lamp},
    {level::kPropList, ObjectKind::Prop},
    {level::kRoomPointList, ObjectKind::PathPoint},
    {level::kStagePointList, ObjectKind::PathPoint},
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
    if (object.isCreature()) {
        return ObjectKind::Creature;
    }
    const auto found = std::ranges::find_if(
        kLists, [&](const auto& list) { return object.tag.starts_with(list.first); });
    return found != kLists.end() ? found->second : ObjectKind::Actor;
}

}  // namespace stageforge
