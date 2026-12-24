#include "ui/topics/object_json.hpp"

#include <format>

#include "scene/exit_json.hpp"
#include "scene/exits.hpp"
#include "scene/layout_patch.hpp"
#include "scene/light_json.hpp"
#include "scene/object_kind.hpp"
#include "utility/json_numbers.hpp"

namespace stageforge {

using nlohmann::json;

namespace {

ObjectKind shownKind(const Object& object, const Editor& editor) {
    const ObjectKind kind = kindOf(object);
    const bool onGround = kind == ObjectKind::NumberedExit && editor.view().hasPlace(object);
    return onGround ? ObjectKind::Exit : kind;
}

json pathToJson(const PathSpot& spot) {
    return {{"path", spot.path},
            {"point", spot.point},
            {"count", spot.pointCount},
            {"closed", spot.closed}};
}

}  // namespace

json listFiles(const std::vector<GameFile>& files) {
    json out = json::array();
    for (const GameFile& file : files) {
        out.push_back({{"archive", file.archive}, {"file", file.file}});
    }
    return out;
}

json listItem(const Object& object, const Editor& editor) {
    return {{"id", object.id},
            {"kind", nameOf(shownKind(object, editor))},
            {"layer", orNull(layerOf(object.tag))},
            {"name", object.name},
            {"tag", object.tag},
            {"row", object.isExitRow()},
            {"room", orNull(editor.view().roomOf(object))},
            {"params", std::format("{:08X}", object.params)},
            {"angle", object.angle},
            {"script", object.script},
            {"live", object.onlyInGame},
            {"placed", editor.view().hasPlace(object)},
            {"arrival", object.isSpawn() ? json(arrivalNumber(object)) : json(nullptr)},
            {"path", object.path ? pathToJson(*object.path) : json(nullptr)},
            {"exit", object.exit ? exitToJson(*object.exit) : json(nullptr)}};
}

json details(const Object& object, const Editor& editor) {
    json out = listItem(object, editor);
    out["position"] = {object.position.x, object.position.y, object.position.z};
    out["scale"] = nullptr;
    if (hasScale(object.tag)) {
        out["scale"] = {object.scale.x, object.scale.y, object.scale.z};
    }
    out["model"] = object.model;
    out["modelFiles"] = listFiles(editor.view().modelFiles(object));
    out["use"] = nameOf(object.use);
    out["light"] = object.light ? lightToJson(*object.light) : json(nullptr);
    return out;
}

}  // namespace stageforge
