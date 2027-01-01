#include "ui/topics/object_json.hpp"

#include <format>

#include "courage/level/exit_json.hpp"
#include "courage/level/exits.hpp"
#include "courage/level/layout_patch.hpp"
#include "courage/level/light_json.hpp"
#include "project/shaders.hpp"
#include "scene/level.hpp"
#include "scene/object_kind.hpp"
#include "scene/switches.hpp"
#include "stagekit/framework/option_json.hpp"
#include "stagekit/utility/json_numbers.hpp"
#include "ui/topics/world_json.hpp"

namespace stageforge {

using nlohmann::json;

namespace {

ObjectKind shownKind(const Object& object, const Editor& editor) {
    const ObjectKind kind = kindOf(object);
    const bool onGround = kind == ObjectKind::NumberedExit && editor.view().hasPlace(object);
    return onGround ? ObjectKind::Exit : kind;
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

json scriptSwitches(const Object& object) {
    json out = json::array();
    for (const std::string_view name : {"switch", "gate"}) {
        const auto found = object.scriptValues.find(std::string(name));
        if (found == object.scriptValues.end()) {
            continue;
        }
        if (const double* const number = std::get_if<double>(&found->second)) {
            out.push_back(static_cast<int>(*number));
        }
    }
    return out;
}

}  // namespace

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

json listFiles(const std::vector<GameFile>& files) {
    json out = json::array();
    for (const GameFile& file : files) {
        out.push_back({{"archive", file.archive}, {"file", file.file}});
    }
    return out;
}

json listItem(const Object& object, const Editor& editor) {
    return {
        {"id", object.id},
        {"kind", nameOf(shownKind(object, editor))},
        {"layer", stagekit::orNull(level::layerOf(object.tag))},
        {"name", object.name},
        {"tag", object.tag},
        {"row", object.isExitRow()},
        {"room", object.isProp() ? json(nullptr) : stagekit::orNull(editor.view().roomOf(object))},
        {"params", std::format("{:08X}", object.params)},
        {"angle", object.angle},
        {"script", object.script},
        {"scriptSwitches", scriptSwitches(object)},
        {"ownEffect", ownEffectOf(object, editor.document())},
        {"live", object.onlyInGame},
        {"change", changeOf(object, editor.document())},
        {"placed", editor.view().hasPlace(object)},
        {"arrival", object.isSpawn() ? json(arrivalNumber(object)) : json(nullptr)},
        {"path", object.path ? pathToJson(*object.path) : json(nullptr)},
        {"exit", object.exit ? level::exitToJson(*object.exit) : json(nullptr)}};
}

json listMaterials(const std::set<std::string>& names) {
    json out = json::array();
    for (const std::string& name : names) {
        out.push_back({{"name", name}, {"effect", shaderOf(name)}});
    }
    return out;
}

json details(const Object& object, const Editor& editor) {
    json out = listItem(object, editor);
    const auto& place = editor.document().place();
    const stagekit::Vec3 position = place ? place->inGame(object.position) : object.position;
    const PlaceAxes axes = place ? place->axes : PlaceAxes();
    const stagekit::Vec3 numbers = axes.written(position);
    out["position"] = {numbers.x, numbers.y, numbers.z};
    out["axes"] = json::array();
    for (std::size_t axis = 0; axis < 3; ++axis) {
        out["axes"].push_back(
            {{"name", axes.name(axis)}, {"line", std::string(1, axes.line(axis))}});
    }
    out["facts"] = object.isProp() ? json(object.prop->facts) : json::array();
    out["area"] = "";
    if (object.isProp() && place && place->world) {
        const AreaBook& areas = place->world->areas;
        if (const auto area = areas.around(position.x, position.z)) {
            out["area"] = areas.pathOf(*area);
        }
    }
    out["prop"] = nullptr;
    out["asset"] = nullptr;
    if (object.isProp()) {
        out["prop"] = {{"id", object.prop->id},
                       {"region", object.prop->region},
                       {"whole", object.prop->whole},
                       {"split", editor.objects().hasOtherPieces(object.id)}};
        out["asset"] = modelToJson(editor, object.model);
    }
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
    out["modelProblem"] = editor.view().modelProblem(object);
    out["triggers"] = canTrigger(object);
    out["sources"] = nullptr;
    if (canWait(object)) {
        out["sources"] = SwitchBoard(editor.scene()).sources(object);
    }
    out["isRoom"] = object.plan.has_value();
    out["modelFiles"] = listFiles(editor.view().modelFiles(object));
    out["materials"] = listMaterials(editor.view().ownMaterials(object));
    out["use"] = nameOf(object.use);
    out["light"] = object.light ? lightToJson(*object.light) : json(nullptr);
    out["lamp"] = object.lamp ? lampToJson(*object.lamp) : json(nullptr);
    out["flame"] = editor.view().burns(object) ? flameToJson(object.flame) : json(nullptr);
    out["loops"] = object.loops;
    return out;
}

}  // namespace stageforge
