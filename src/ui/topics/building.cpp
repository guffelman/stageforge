#include <functional>
#include <utility>

#include "scene/level.hpp"
#include "ui/topics/topics.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

void changeBrush(const json& in, Brush& brush) {
    if (in.contains("kind")) {
        brush.kind = readBrush(in.at("kind").get<std::string>());
    }
    if (in.contains("paint")) {
        brush.paint = level::readPaint(in.at("paint").get<std::string>());
        brush.kind = BrushKind::Paint;
    }
    brush.setRadius(in.value("radius", brush.radius));
    brush.setStrength(in.value("strength", brush.strength));
}

PlantChoice readPlant(const json& in) {
    if (in.contains("piece")) {
        return PiecePlant{in.at("piece").get<std::string>()};
    }
    return ReadyPlant{in.at("ready").get<std::string>()};
}

Planting readPlanting(const json& in) {
    Planting out;
    for (const auto& ground : in.at("grounds")) {
        out.grounds.push_back(level::readPaint(ground.get<std::string>()));
    }
    out.spacing = in.at("spacing").get<float>();
    out.most = in.at("most").get<std::size_t>();
    out.seed = in.at("seed").get<std::uint32_t>();
    return out;
}

}  // namespace

void addBuilding(const UiPorts& ui, Editor& editor) {
    const auto thenShow = [&ui](std::function<void()> add) {
        return [&ui, add = std::move(add)](const json&) {
            add();
            ui.feed.show("view");
        };
    };
    ui.commands.add("mode", [&](const json& in) {
        editor.setMode(readMode(in.at("mode").get<std::string>()));
    });
    ui.commands.add("addExit", thenShow([&] { editor.tools().addExit(); }));
    ui.commands.add("addArrival", thenShow([&] { editor.tools().addArrival(); }));
    ui.commands.add("arrivals", [&](const json& in) {
        editor.document().listArrivals(in.at("stage").get<std::string>());
    });
    ui.commands.add("addLand", thenShow([&] {
                        editor.landTool().addLand();
                        editor.setMode(Mode::Land);
                    }));
    ui.commands.add("brush", [&](const json& in) { changeBrush(in, editor.landTool().brush()); });
    ui.commands.add("resizeBrush", [&](const json& in) {
        const auto by = in.at("by").get<float>();
        if (editor.mode() == Mode::Paint) {
            editor.paintTool().resize(by);
            return;
        }
        Brush& brush = editor.landTool().brush();
        brush.setRadius(brush.radius * by);
    });
    ui.commands.add("barrierHeight", [&](const json& in) {
        editor.barrierTool().setHeight(in.at("height").get<float>());
    });
    ui.commands.add("shapeLand", [&](const json& in) {
        editor.landscaper().shape(
            {readLandform(in.at("form").get<std::string>()), in.at("seed").get<std::uint32_t>(),
             in.at("height").get<float>(), in.at("cliffs").get<bool>()},
            in.at("preview").get<bool>());
    });
    ui.commands.add("plant", [&](const json& in) {
        editor.landscaper().plant(readPlant(in), readPlanting(in));
    });
    ui.commands.add("clearPlants",
                    [&](const json& in) { editor.landscaper().clear(readPlant(in)); });
    ui.commands.add("addWeather", thenShow([&] { editor.tools().addWeather(); }));
    ui.commands.add("addLight", thenShow([&] {
                        editor.setMode(Mode::Edit);
                        editor.tools().addLight();
                    }));
    ui.commands.add("addLamp", thenShow([&] {
                        editor.setMode(Mode::Edit);
                        editor.tools().addLamp();
                    }));
    ui.commands.add("takeSky", [&](const json& in) {
        editor.document().takeSky(in.at("stage").get<std::string>());
    });
}

void sendArrivals(UiFeed& feed, const ArrivalList& list) {
    json arrivals = json::array();
    for (const level::Arrival& arrival : list.arrivals) {
        arrivals.push_back({{"room", arrival.room}, {"spawn", arrival.spawn}});
    }
    feed.send({{"type", "arrivals"}, {"stage", list.stage}, {"arrivals", std::move(arrivals)}});
}

}  // namespace stageforge
