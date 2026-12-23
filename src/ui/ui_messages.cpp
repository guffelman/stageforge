#include "ui/ui_messages.hpp"

#include <algorithm>
#include <array>
#include <format>
#include <nlohmann/json.hpp>
#include <string_view>

#include "scene/exit_json.hpp"
#include "scene/exits.hpp"
#include "scene/layout_patch.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr std::array<std::string_view, 4> kGameStates{"stopped", "starting", "playing", "stopping"};

json orNull(const std::optional<unsigned>& value) { return value ? json(*value) : json(nullptr); }

json listItem(const Object& object, const Editor& editor) {
    return {{"id", object.id},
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

}  // namespace

json actorsMessage(const std::vector<ActorEntry>& actors) {
    json items = json::array();
    for (const ActorEntry& entry : actors) {
        items.push_back(
            {{"name", entry.sample.name}, {"tag", entry.sample.tag}, {"uses", entry.uses}});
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
    const Object* object = editor.selection().object();
    const History& history = editor.document().history();
    return {{"type", "state"},
            {"selected", object != nullptr ? details(*object, editor) : json(nullptr)},
            {"tool", kToolNames[static_cast<std::size_t>(editor.handles().tool())]},
            {"snapping", editor.handles().snapping()},
            {"speed", editor.navigator().camera().speed()},
            {"hour", editor.navigator().hour()},
            {"layer", orNull(editor.view().layer())},
            {"room", orNull(editor.view().rooms().current())},
            {"solids", editor.view().solids()},
            {"canUndo", history.canUndo()},
            {"canRedo", history.canRedo()},
            {"unsaved", editor.document().unsaved()}};
}

std::optional<unsigned> readNumber(const json& in) {
    if (in.is_null()) {
        return std::nullopt;
    }
    return in.get<unsigned>();
}

Object readEdit(Object object, const json& in, const Scene& scene) {
    object.name = in.value("name", object.name);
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
        const float largest = object.isModel() ? kMaxModelScale : kMaxScale;
        const auto clamp = [&](float value) { return std::clamp(value, kScaleStep, largest); };
        object.scale = {clamp(scale[0]), clamp(scale[1]), clamp(scale[2])};
    }
    object.angle = in.value("angle", object.angle);
    object.setId = in.value("setId", object.setId);
    return object;
}

}  // namespace stageforge
