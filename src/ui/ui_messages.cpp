#include "ui/ui_messages.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <iterator>
#include <nlohmann/json.hpp>
#include <string_view>

#include "scene/exit_json.hpp"
#include "scene/exits.hpp"
#include "scene/layout_patch.hpp"
#include "scene/light_json.hpp"
#include "scene/object_kind.hpp"
#include "stagekit/utility/error.hpp"
#include "ui/ui_assets.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr std::array<std::string_view, 4> kGameStates{"stopped", "starting", "playing", "stopping"};

json orNull(const std::optional<unsigned>& value) { return value ? json(*value) : json(nullptr); }

ObjectKind shownKind(const Object& object, const Editor& editor) {
    const ObjectKind kind = kindOf(object);
    const bool onGround = kind == ObjectKind::NumberedExit && editor.view().hasPlace(object);
    return onGround ? ObjectKind::Exit : kind;
}

json listItem(const Object& object, const Editor& editor) {
    return {{"id", object.id},
            {"kind", nameOf(shownKind(object, editor))},
            {"layer", orNull(layerOf(object.tag))},
            {"name", object.name},
            {"tag", object.tag},
            {"room", orNull(editor.view().roomOf(object))},
            {"params", std::format("{:08X}", object.params)},
            {"angle", object.angle},
            {"script", object.script},
            {"placed", editor.view().hasPlace(object)},
            {"arrival", object.isSpawn() ? json(arrivalNumber(object)) : json(nullptr)},
            {"exit", object.exit ? exitToJson(*object.exit) : json(nullptr)}};
}

json details(const Object& object, const Editor& editor) {
    json out = listItem(object, editor);
    out["position"] = {object.position.x, object.position.y, object.position.z};
    out["setId"] = object.setId;
    out["scale"] = nullptr;
    if (hasScale(object.tag)) {
        out["scale"] = {object.scale.x, object.scale.y, object.scale.z};
    }
    out["model"] = object.model;
    out["use"] = nameOf(object.use);
    out["light"] = object.light ? lightToJson(*object.light) : json(nullptr);
    return out;
}

json clipItem(const ClipInfo& clip, const Swaps& swaps) {
    const auto swap = swaps.find(clip.name);
    return {{"archive", clip.name.archive},
            {"file", clip.name.file},
            {"frames", clip.playback.frames},
            {"loops", clip.playback.loops},
            {"source", swap != swaps.end() ? json(swap->second.source) : json(nullptr)}};
}

json toJson(const std::optional<ScreenBox>& box) {
    if (!box) {
        return nullptr;
    }
    return {{"left", (box->low.x + 1) / 2},
            {"top", (1 - box->high.y) / 2},
            {"width", (box->high.x - box->low.x) / 2},
            {"height", (box->high.y - box->low.y) / 2}};
}

json toJson(const LandTool& tool) {
    const Brush& brush = tool.brush();
    return {{"placed", tool.hasLand()},
            {"kind", kBrushNames[static_cast<std::size_t>(brush.kind)]},
            {"paint", kPaintNames[static_cast<std::size_t>(brush.paint)]},
            {"radius", brush.radius},
            {"strength", brush.strength}};
}

json toJson(const MenuItem& item) {
    return {{"title", item.title},
            {"command", item.isLine() ? json(nullptr) : json::parse(item.command)},
            {"keys", item.shortcut ? item.shortcut->text() : ""},
            {"enabled", item.isEnabled()},
            {"checked", item.isChecked()}};
}

}  // namespace

json actorsMessage(const std::vector<ActorEntry>& actors) {
    json items = json::array();
    for (const ActorEntry& entry : actors) {
        items.push_back({{"name", entry.sample.name},
                         {"kind", nameOf(kindOf(entry.sample))},
                         {"uses", entry.uses}});
    }
    return {{"type", "actors"}, {"actors", std::move(items)}};
}

json arrivalsMessage(const ArrivalList& list) {
    json arrivals = json::array();
    for (const Arrival& arrival : list.arrivals) {
        arrivals.push_back({{"room", arrival.room}, {"spawn", arrival.spawn}});
    }
    return {{"type", "arrivals"}, {"stage", list.stage}, {"arrivals", std::move(arrivals)}};
}

json clipsMessage(const Animations& animations, const std::string& key) {
    json out{
        {"type", "clips"},    {"clips", json::array()}, {"playing", nullptr},
        {"default", nullptr}, {"motion", ""},           {"motions", json::array()},
    };
    const Animations::Actor* actor = animations.find(key);
    if (actor == nullptr) {
        return out;
    }
    const Swaps& swaps = animations.swaps();
    for (const ClipInfo& clip : actor->clips) {
        out["clips"].push_back(clipItem(clip, swaps));
    }
    out["playing"] = actor->clip.path();
    out["default"] = actor->defaultClip.path();
    if (const auto swap = swaps.find(actor->clip); swap != swaps.end()) {
        out["motion"] = swap->second.motion;
        out["motions"] = animations.motions(actor->clip);
    }
    return out;
}

json playMessage(const Playtest& playtest) {
    json frameworks = json::array();
    for (const auto& framework : playtest.frameworks()) {
        frameworks.push_back({{"id", framework->id()}, {"title", framework->title()}});
    }
    return {{"type", "play"},
            {"state", kGameStates[static_cast<std::size_t>(playtest.game().state())]},
            {"framework", playtest.framework().id()},
            {"frameworks", std::move(frameworks)},
            {"program", playtest.program().string()},
            {"problems", playtest.game().problems()}};
}

json sceneMessage(const Editor& editor) {
    json objects = json::array();
    for (const auto& [id, object] : editor.scene().objects()) {
        objects.push_back(listItem(object, editor));
    }
    return {{"type", "scene"}, {"stage", editor.scene().stage()}, {"objects", std::move(objects)}};
}

json stateMessage(Editor& editor) {
    const Object* object = editor.selection().only();
    const History& history = editor.document().history();
    return {{"type", "state"},
            {"selected", object != nullptr ? details(*object, editor) : json(nullptr)},
            {"chosen", editor.selection().ids()},
            {"box", toJson(editor.handles().box())},
            {"tool", kToolNames[static_cast<std::size_t>(editor.handles().tool())]},
            {"snapping", editor.handles().snapping()},
            {"speed", editor.navigator().camera().speed()},
            {"hour", editor.navigator().hour()},
            {"layer", orNull(editor.view().layer())},
            {"room", orNull(editor.view().rooms().current())},
            {"solids", editor.view().solids()},
            {"mode", kModeNames[static_cast<std::size_t>(editor.mode())]},
            {"canPick", editor.canPick()},
            {"canShape", editor.document().isCustom()},
            {"land", toJson(editor.landTool())},
            {"pickedParts", editor.pieceTool().chosen().parts.size()},
            {"canUndo", history.canUndo()},
            {"canRedo", history.canRedo()},
            {"unsaved", editor.document().unsaved()}};
}

json menusMessage(const std::vector<Menu>& menus) {
    json out = json::array();
    for (const Menu& menu : menus) {
        json items = json::array();
        std::ranges::transform(menu.items, std::back_inserter(items),
                               [](const MenuItem& item) { return toJson(item); });
        out.push_back({{"title", menu.title}, {"items", std::move(items)}});
    }
    return {{"type", "menus"}, {"menus", std::move(out)}};
}

json piecesMessage(const PieceShelf& shelf) {
    json pieces = json::array();
    const auto add = [&](const std::vector<Piece>& from, bool own) {
        for (const Piece& piece : from) {
            const auto picture = shelf.picture(piece);
            pieces.push_back({{"title", piece.title},
                              {"stage", piece.stage},
                              {"own", own},
                              {"picture", picture ? json(std::string(kPictureFolder) + *picture)
                                                  : json(nullptr)}});
        }
    };
    add(shelf.library().own(), true);
    add(shelf.library().builtIn(), false);
    return {{"type", "pieces"}, {"pieces", std::move(pieces)}};
}

std::optional<unsigned> readNumber(const json& in) {
    if (in.is_null()) {
        return std::nullopt;
    }
    return in.get<unsigned>();
}

void readBrush(const json& in, Brush& brush) {
    if (in.contains("kind")) {
        brush.kind = readBrush(in.at("kind").get<std::string>());
    }
    if (in.contains("paint")) {
        brush.paint = readPaint(in.at("paint").get<std::string>());
        brush.kind = BrushKind::Paint;
    }
    brush.setRadius(in.value("radius", brush.radius));
    brush.setStrength(in.value("strength", brush.strength));
}

Object readEdit(Object object, const json& in, const Scene& scene) {
    object.name = in.value("name", object.name);
    if (!nameFits(object)) {
        stagekit::fail("a name in the game has 1 to 7 letters");
    }
    if (in.contains("params")) {
        const auto row = exitRow(object);
        object.params =
            static_cast<std::uint32_t>(std::stoul(in.at("params").get<std::string>(), nullptr, 16));
        if (exitRow(object) != row) {
            readDestination(object, scene);
        }
    }
    if (in.contains("exit") && canLead(object)) {
        object.exit = readExit(in.at("exit"));
    }
    if (in.contains("position")) {
        const auto position = in.at("position").get<std::array<float, 3>>();
        object.position = {position[0], position[1], position[2]};
    }
    if (in.contains("scale")) {
        const auto scale = in.at("scale").get<std::array<float, 3>>();
        object.scale = fitScale(object, {scale[0], scale[1], scale[2]});
    }
    object.angle = in.value("angle", object.angle);
    object.setId = in.value("setId", object.setId);
    object.use = readUse(in.value("use", nameOf(object.use)));
    if (in.contains("light") && object.light) {
        if (StageLight light = readLight(in.at("light")); light != *object.light) {
            object.light = std::make_shared<const StageLight>(std::move(light));
        }
    }
    return object;
}

}  // namespace stageforge
