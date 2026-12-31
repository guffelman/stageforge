#include "ui/topics/topics.hpp"

#include <algorithm>
#include <cstddef>
#include <vector>

#include "stagekit/utility/json_numbers.hpp"
#include "world/world_info.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

bool isReady(PictureShelf::State state) { return state == PictureShelf::State::Ready; }

json squareOf(const MapSquare& square) {
    return {{"x", square.x}, {"z", square.z}, {"size", square.size}};
}

json mapMessage(WorldDesk& desk) {
    const WorldMap& map = desk.map();
    json out{{"type", "map"}, {"square", nullptr}};
    if (const auto& square = map.square()) {
        out["square"] = squareOf(*square);
        out["lastLevel"] = map.lastLevel();
        out["tile"] = kTilePixels;
        out["sea"] = nullptr;
        if (const auto sea = map.sea()) {
            out["sea"] = squareOf(sea->square);
            out["sea"]["file"] = sea->file;
        }
    }
    return out;
}

json tilesMessage(WorldDesk& desk) {
    json tiles = json::array();
    for (const WorldMap::Shown& shown : desk.map().tiles()) {
        tiles.push_back({{"level", shown.tile.level},
                         {"x", shown.tile.x},
                         {"y", shown.tile.y},
                         {"file", shown.file}});
    }
    const WorldMap::Progress progress = desk.map().progress();
    const auto all = static_cast<double>(std::max<std::size_t>(progress.all, 1));
    return {{"type", "tiles"},
            {"tiles", std::move(tiles)},
            {"share", static_cast<double>(progress.done) / all},
            {"waiting", progress.waiting},
            {"failed", progress.failed},
            {"missing", progress.missing},
            {"problem", progress.problem}};
}

json shapesMessage(WorldDesk& desk) {
    json layers = json::array();
    for (const MapLayers::Drawn& drawn : desk.mapLayers().drawn()) {
        json shapes = json::array();
        for (const MapLayers::Shape& shape : drawn.shapes) {
            shapes.push_back(
                {{"id", shape.id}, {"points", shape.points}, {"closed", shape.closed}});
        }
        layers.push_back({{"layer", drawn.layer},
                          {"color", desk.layers().info(drawn.layer).color},
                          {"shapes", std::move(shapes)},
                          {"hasMore", drawn.hasMore}});
    }
    return {{"type", "mapShapes"},
            {"layers", std::move(layers)},
            {"isTooWide", desk.mapLayers().isTooWide()}};
}

std::vector<MapTile> readTiles(const json& in) {
    std::vector<MapTile> out;
    for (const json& tile : in) {
        out.push_back(
            {tile.at(0).get<unsigned>(), tile.at(1).get<unsigned>(), tile.at(2).get<unsigned>()});
    }
    return out;
}

}  // namespace

void addMap(const UiPorts& ui, Editor& editor) {
    ui.commands.add("mapView", [&](const json& in) {
        editor.desk().map().look(readTiles(in.at("tiles")), in.at("onScreen").get<std::size_t>());
        const json& box = in.at("box");
        if (box.is_null()) {
            editor.desk().mapLayers().hide();
        } else {
            const auto side = [&](std::size_t at) {
                return stagekit::checkedNumber<float>(box.at(at));
            };
            editor.desk().mapLayers().look({side(0), side(1), side(2), side(3)});
        }
    });
    ui.commands.add("mapSpace", [&](const json& in) {
        editor.desk().chooseSpace(in.at("gigabytes").get<unsigned>());
    });
    ui.feed.watch([&] { return mapMessage(editor.desk()); });
    ui.feed.watch([&] { return editor.desk().map().revision(); },
                  [&] { return tilesMessage(editor.desk()); });
    ui.feed.watch([&] { return editor.desk().mapLayers().revision(); },
                  [&] { return shapesMessage(editor.desk()); });
    ui.feed.always([&] {
        WorldDesk& desk = editor.desk();
        json files = json::array();
        for (const std::string& file : desk.shelf().takeNew()) {
            if (isReady(desk.shelf().state(file))) {
                files.push_back(file);
            }
        }
        if (!files.empty()) {
            ui.feed.send({{"type", "drawn"}, {"files", std::move(files)}});
        }
    });
}

}  // namespace stageforge
