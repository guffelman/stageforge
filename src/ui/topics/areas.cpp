#include "ui/topics/topics.hpp"

#include <array>
#include <memory>
#include <string>

#include "world/land_borders.hpp"
#include "world/world_info.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr std::array<const char*, 5> kTypes{"world", "area", "group", "spot", "marker"};

json areasMessage(const Editor& editor) {
    json out{{"type", "areas"}, {"levels", json::array()}, {"areas", json::array()}};
    if (!editor.world().isOpen()) {
        return out;
    }
    const AreaBook& book = editor.world().info().areas;
    for (const stagekit::AreaLevel& level : book.levels()) {
        out["levels"].push_back(level.title);
    }
    for (const AreaBook::Area& area : book.all()) {
        out["areas"].push_back({{"title", area.about.title},
                                {"level", area.level},
                                {"parent", area.parent ? json(*area.parent) : json(nullptr)},
                                {"x", area.about.position.x},
                                {"z", area.about.position.z},
                                {"size", area.size}});
    }
    return out;
}

json bordersMessage(const WorldInfo& world) {
    json borders = json::array();
    for (const AreaBook::Area& area : world.areas.all()) {
        json outlines = json::array();
        for (const BorderLine& outline : bordersOnLand(area.about.outlines, world)) {
            json& points = outlines.emplace_back(json::array());
            for (const stagekit::Vec3& point : outline) {
                points.push_back({point.x, point.z});
            }
        }
        borders.push_back(std::move(outlines));
    }
    return {{"type", "borders"}, {"borders", std::move(borders)}};
}

json chosenMessage(const AreaTree& tree) {
    return {{"type", "area"},
            {"area", tree.selected() ? json(*tree.selected()) : json(nullptr)},
            {"row", tree.shown() ? json(*tree.shown()) : json(nullptr)}};
}

json areaRow(Editor& editor, const AreaTree::Row& row) {
    const AreaTree& tree = editor.desk().areas();
    const WorldInfo& info = editor.world().info();
    json out{{"type", kTypes[static_cast<std::size_t>(row.type)]},
             {"depth", row.depth},
             {"title", "Whole world"},
             {"note", ""}};
    if (row.type == AreaTree::Type::Spot) {
        const stagekit::WorldSpot& spot = info.spots.at(row.id);
        out["key"] = "spot " + spot.id;
        out["title"] = spot.title;
        out["spot"] = row.id;
        return out;
    }
    if (row.type == AreaTree::Type::Marker) {
        const stagekit::WorldMarker& marker = editor.desk().markers().list()->at(row.id);
        out["key"] = "marker " + marker.id;
        out["title"] = marker.title;
        out["marker"] = row.id;
        return out;
    }
    out["key"] = tree.keyOf(row);
    out["count"] = tree.count(row);
    out["open"] = tree.isOpen(row);
    if (row.type == AreaTree::Type::Group) {
        out["title"] = tree.group(row).title;
    } else if (row.type == AreaTree::Type::Area) {
        const AreaBook::Area& area = info.areas.at(row.id);
        out["title"] = area.about.title;
        out["area"] = row.id;
        out["more"] = !area.below.empty() || tree.countIn(row.id) > 0;
        if (area.level < info.areas.levels().size()) {
            out["note"] = info.areas.levels()[area.level].title;
        }
    }
    return out;
}

}  // namespace

void addAreas(const UiPorts& ui, Editor& editor) {
    ui.commands.add("turnArea", [&](const json& in) {
        editor.desk().areas().turn(in.at("key").get<std::string>());
    });
    ui.commands.add("selectArea", [&](const json& in) {
        const json& area = in.at("area");
        if (area.is_null()) {
            editor.desk().areas().select(std::nullopt);
        } else if (in.value("go", false)) {
            editor.desk().goToArea(area.get<AreaId>());
        } else {
            editor.desk().areas().select(area.get<AreaId>());
        }
    });
    ui.commands.add("showBorders", [&](const json& in) {
        if (in.at("on").get<bool>() && editor.world().isOpen()) {
            ui.feed.send(bordersMessage(editor.world().info()));
        } else {
            ui.feed.send({{"type", "borders"}, {"borders", nullptr}});
        }
    });
    ui.feed.watch([&] { return editor.world().isOpen() ? &editor.world().info() : nullptr; },
                  [&] { return areasMessage(editor); });
    ui.feed.watch([&] { return editor.desk().areas().revision(); },
                  [&] { return chosenMessage(editor.desk().areas()); });
    ui.pages.offer("areas", {.revision = [&] { return editor.desk().areas().revision(); },
                             .search =
                                 [&](const json& query) {
                                     AreaTree& tree = editor.desk().areas();
                                     tree.search(query.at("words").get<std::string>());
                                     return tree.rows().size();
                                 },
                             .row =
                                 [&](std::size_t row) {
                                     return areaRow(editor, editor.desk().areas().rows()[row]);
                                 }});
}

}  // namespace stageforge
