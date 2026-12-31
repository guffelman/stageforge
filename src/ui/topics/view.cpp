#include "scene/level.hpp"
#include "ui/topics/topics.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>

#include "courage/level/light_json.hpp"
#include "scene/building.hpp"
#include "stagekit/utility/json_numbers.hpp"
#include "ui/topics/object_json.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr float kMinutes = 60;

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
    return {{"placed", tool.hasLand()},     {"kind", nameOf(brush.kind)},
            {"paint", nameOf(brush.paint)}, {"radius", brush.radius},
            {"strength", brush.strength},   {"smallest", Brush::kMinRadius},
            {"largest", Brush::kMaxRadius}};
}

json pointedMessage(const PointTool& tool) {
    json out{{"type", "worldPointed"}, {"point", nullptr}, {"object", nullptr}};
    if (const auto& pointed = tool.pointed()) {
        out["point"] = {pointed->point.x, pointed->point.y, pointed->point.z};
        out["object"] = stagekit::orNull(pointed->object);
    }
    return out;
}

json weatherNames(const std::shared_ptr<const OpenPlace>& place) {
    json out = json::array();
    if (place != nullptr) {
        std::ranges::transform(place->weathers, std::back_inserter(out), &stagekit::Weather::name);
    }
    return out;
}

json qualityMessage(const ViewQuality& quality) {
    json steps = json::array();
    std::ranges::transform(kQualitySteps, std::back_inserter(steps), &QualityStep::name);
    return {{"type", "quality"},
            {"step", quality.step().name},
            {"steps", std::move(steps)},
            {"scale", quality.scale()},
            {"stepScale", quality.step().scale},
            {"ownScale", quality.hasOwnScale()},
            {"leastScale", kLeastScale},
            {"mostScale", kMostScale},
            {"width", quality.drawn().width},
            {"height", quality.drawn().height}};
}

json stateMessage(Editor& editor) {
    const std::vector<const Object*> picked = editor.selection().objects();
    const Object* object = editor.selection().only();
    if (object == nullptr && editor.world().isOpen() && !picked.empty()) {
        object = mainOf(picked);
    }
    return {{"type", "state"},
            {"selected", object != nullptr ? details(*object, editor) : json(nullptr)},
            {"selectedIds", editor.selection().ids()},
            {"box", toJson(editor.handles().box())},
            {"tool", nameOf(editor.handles().tool())},
            {"hour", std::round(editor.navigator().hour() * kMinutes) / kMinutes},
            {"dayPart", timeOfDay(editor.navigator().hour())},
            {"layer", stagekit::orNull(editor.view().layer())},
            {"room", stagekit::orNull(editor.view().rooms().current())},
            {"solids", editor.view().solids()},
            {"missing", editor.view().showsMissing()},
            {"sight", editor.view().sight()},
            {"whole", editor.handles().picksWhole()},
            {"weather", editor.view().weather()},
            {"weathers", weatherNames(editor.document().place())},
            {"paths", editor.view().paths()},
            {"probes", editor.view().showsProbes()},
            {"mode", nameOf(editor.mode())},
            {"canPick", editor.canPick()},
            {"canShape", editor.document().isOpen() && editor.document().place() == nullptr},
            {"land", toJson(editor.landTool())},
            {"barrier",
             {{"height", editor.barrierTool().height()},
              {"lowest", BarrierTool::kLowest},
              {"highest", BarrierTool::kHighest}}},
            {"pickedParts", editor.pieceTool().chosen().parts.size()},
            {"scriptUnsaved", editor.document().script().unsaved()},
            {"unsaved", editor.document().unsaved() || editor.document().needsBuild()}};
}

}  // namespace

void addView(const UiPorts& ui, Editor& editor, FramePace& pace, ViewQuality& quality,
             std::optional<Area>& area) {
    ui.commands.add("viewport", [&](const json& in) {
        area = Area{in.at("x").get<float>(), in.at("y").get<float>(),
                    std::max(in.at("width").get<float>(), 1.0F),
                    std::max(in.at("height").get<float>(), 1.0F)};
    });
    ui.commands.add("placeAt", [&](const json& in) {
        const float x = in.at("x").get<float>();
        const float y = in.at("y").get<float>();
        if (area && area->holds(x, y)) {
            editor.tools().aim(
                editor.navigator().camera().ray(area->across(x), area->up(y), area->aspect()));
            ui.commands.perform(in.at("command"));
            editor.tools().aim(std::nullopt);
        }
    });
    ui.commands.add("layer", [&](const json& in) {
        editor.navigator().showLayer(stagekit::readOptional(in.at("layer")));
    });
    ui.commands.add("room", [&](const json& in) {
        const auto room = stagekit::readOptional(in.at("room"));
        if (room && in.value("go", false)) {
            editor.navigator().goToRoom(*room);
        } else {
            editor.navigator().showRoom(room);
        }
    });
    ui.commands.add(
        "hour", [&](const json& in) { editor.navigator().setHour(in.at("hour").get<float>()); });
    ui.commands.add("frameRate",
                    [&](const json& in) { pace.setRate(in.at("rate").get<unsigned>()); });
    ui.commands.add("quality", [&](const json& in) {
        quality.choose(readQuality(in.at("step").get<std::string>()));
    });
    ui.commands.add("viewScale", [&](const json& in) {
        const json& percent = in.at("percent");
        quality.setScale(percent.is_null() ? std::nullopt
                                           : std::optional(readScale(percent.get<int>())));
    });
    ui.commands.add("paths", [&](const json& in) {
        editor.navigator().showPaths(in.value("on", !editor.view().paths()));
    });
    ui.commands.add("probes", [&](const json& in) {
        editor.navigator().showProbes(in.value("on", !editor.view().showsProbes()));
    });
    ui.commands.add("solids", [&](const json& in) {
        editor.navigator().showSolids(in.value("on", !editor.view().solids()));
    });
    ui.commands.add("missing", [&](const json& in) {
        editor.showMissing(in.value("on", !editor.view().showsMissing()));
    });
    ui.commands.add("pickWhole",
                    [&](const json& in) { editor.handles().pickWhole(in.at("on").get<bool>()); });
    ui.commands.add("sight", [&](const json& in) {
        const auto sight = stagekit::checkedNumber<float>(in.at("value"));
        editor.setSight(std::clamp(sight, kLeastSight, kMostSight));
    });
    ui.commands.add("weather", [&](const json& in) {
        if (const auto& place = editor.document().place()) {
            const auto weather = in.at("weather").get<std::size_t>();
            editor.setWeather(std::min(weather, place->weathers.size() - 1));
        }
    });
    ui.commands.add("show", [&](const json& in) { ui.feed.show(in.at("tab").get<std::string>()); });
    ui.commands.add(
        "tab", [&](const json& in) { editor.views().setTab(in.at("tab").get<std::string>()); });
    ui.feed.watch([&] { return stateMessage(editor); });
    ui.feed.watch([&] { return qualityMessage(quality); });
    ui.feed.watch([&] { return editor.pointTool().revision(); },
                  [&] { return pointedMessage(editor.pointTool()); });
}

}  // namespace stageforge
