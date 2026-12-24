#include "ui/topics/topics.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

void changeBrush(const json& in, Brush& brush) {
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

}  // namespace

void addBuilding(const UiPorts& ui, Editor& editor) {
    ui.commands.add("mode", [&](const json& in) {
        editor.setMode(readMode(in.at("mode").get<std::string>()));
    });
    ui.commands.add("addExit", [&](const json&) { editor.tools().addExit(); });
    ui.commands.add("addArrival", [&](const json&) { editor.tools().addArrival(); });
    ui.commands.add("arrivals", [&](const json& in) {
        editor.document().listArrivals(in.at("stage").get<std::string>());
    });
    ui.commands.add("addLand", [&](const json&) {
        editor.landTool().addLand();
        editor.setMode(Mode::Land);
    });
    ui.commands.add("brush", [&](const json& in) { changeBrush(in, editor.landTool().brush()); });
    ui.commands.add("resizeBrush", [&](const json& in) {
        Brush& brush = editor.landTool().brush();
        brush.setRadius(brush.radius * in.at("by").get<float>());
    });
    ui.commands.add("addWeather", [&](const json&) { editor.tools().addWeather(); });
    ui.commands.add("addLight", [&](const json&) {
        editor.setMode(Mode::Edit);
        editor.tools().addLight();
    });
    ui.commands.add("takeSky", [&](const json& in) {
        editor.document().takeSky(in.at("stage").get<std::string>());
    });
}

void sendArrivals(UiFeed& feed, const ArrivalList& list) {
    json arrivals = json::array();
    for (const Arrival& arrival : list.arrivals) {
        arrivals.push_back({{"room", arrival.room}, {"spawn", arrival.spawn}});
    }
    feed.send({{"type", "arrivals"}, {"stage", list.stage}, {"arrivals", std::move(arrivals)}});
}

}  // namespace stageforge
