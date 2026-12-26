#include "ui/topics/object_json.hpp"

#include <format>

#include "scene/level.hpp"
#include "scene/object_kind.hpp"
#include "scene/switches.hpp"
#include "stagekit/level/exit_json.hpp"
#include "stagekit/level/exits.hpp"
#include "stagekit/level/layout_patch.hpp"
#include "stagekit/level/light_json.hpp"
#include "stagekit/utility/json_numbers.hpp"
#include "stagekit/utility/option_json.hpp"

namespace stageforge {

using nlohmann::json;

namespace {

ObjectKind shownKind(const Object& object, const Editor& editor) {
    const ObjectKind kind = kindOf(object);
    const bool onGround = kind == ObjectKind::NumberedExit && editor.view().hasPlace(object);
    return onGround ? ObjectKind::Exit : kind;
}

std::string_view changeOf(const Object& object, const Document& document) {
    if (document.isCustom() || object.onlyInGame) {
        return "";
    }
    const Object* before = document.original().find(object.id);
    if (before == nullptr) {
        return "added";
    }
    return *before == object ? "" : "changed";
}

json pathToJson(const level::PathSpot& spot) {
    return {{"path", spot.path},
            {"point", spot.point},
            {"count", spot.pointCount},
            {"closed", spot.closed}};
}

std::string ownEffectOf(const Object& object, const Document& document) {
    if (object.name != stagekit::kEffectActor) {
        return {};
    }
    return document.effects().nameOf(object.params & stagekit::kEffectNumber);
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
            {"layer", stagekit::orNull(level::layerOf(object.tag))},
            {"name", object.name},
            {"tag", object.tag},
            {"row", object.isExitRow()},
            {"room", stagekit::orNull(editor.view().roomOf(object))},
            {"params", std::format("{:08X}", object.params)},
            {"angle", object.angle},
            {"script", object.script},
            {"ownEffect", ownEffectOf(object, editor.document())},
            {"live", object.onlyInGame},
            {"change", changeOf(object, editor.document())},
            {"placed", editor.view().hasPlace(object)},
            {"arrival", object.isSpawn() ? json(arrivalNumber(object)) : json(nullptr)},
            {"path", object.path ? pathToJson(*object.path) : json(nullptr)},
            {"exit", object.exit ? level::exitToJson(*object.exit) : json(nullptr)}};
}

json details(const Object& object, const Editor& editor) {
    json out = listItem(object, editor);
    out["position"] = {object.position.x, object.position.y, object.position.z};
    const stagekit::Vec3 spot = editor.view().shift(object).point(object.position);
    out["spot"] = {spot.x, spot.y, spot.z};
    out["scale"] = nullptr;
    if (level::hasScale(object.tag)) {
        out["scale"] = {object.scale.x, object.scale.y, object.scale.z};
    }
    out["scriptValues"] = json::object();
    for (const auto& [name, value] : object.scriptValues) {
        out["scriptValues"][name] = stagekit::optionToJson(value);
    }
    out["scriptLinks"] = json::array();
    for (const auto& [name, method, target] : object.scriptLinks) {
        out["scriptLinks"].push_back({{"name", name}, {"method", method}, {"target", target}});
    }
    out["model"] = object.model;
    out["triggers"] = canTrigger(object);
    out["sources"] = nullptr;
    if (canWait(object)) {
        out["sources"] = SwitchBoard(editor.scene()).sources(object);
    }
    out["isRoom"] = object.plan.has_value();
    out["modelFiles"] = listFiles(editor.view().modelFiles(object));
    out["use"] = nameOf(object.use);
    out["light"] = object.light ? lightToJson(*object.light) : json(nullptr);
    out["lamp"] = object.lamp ? lampToJson(*object.lamp) : json(nullptr);
    out["flame"] = editor.view().burns(object) ? flameToJson(object.flame) : json(nullptr);
    return out;
}

}  // namespace stageforge
