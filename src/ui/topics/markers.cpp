#include "ui/topics/topics.hpp"

#include <array>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "stagekit/utility/json_numbers.hpp"
#include "ui/topics/marker_json.hpp"
#include "world/marker_colors.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

json markersMessage(WorldDesk& desk) {
    const MarkerBook& book = desk.markers();
    json kinds = json::array();
    const MarkerList* list = book.list().get();
    const auto colors =
        list != nullptr ? colorsOf(list->kinds()) : std::vector<std::array<float, 3>>();
    for (std::size_t kind = 0; list != nullptr && kind < list->kinds().size(); ++kind) {
        const stagekit::MarkerKind& about = list->kind(kind);
        kinds.push_back({{"title", about.title},
                         {"group", about.group},
                         {"color", colors[kind]},
                         {"file", fileOrNull(desk.markerPictures().ofKind(*list, kind))},
                         {"count", list->count(kind)},
                         {"on", book.isOn(kind)}});
    }
    return {{"type", "markers"},
            {"reading", book.isReading()},
            {"problem", book.problem()},
            {"total", list != nullptr ? list->size() : 0},
            {"kinds", std::move(kinds)}};
}

json sidesOf(const MapBox& box) { return {box.west, box.north, box.east, box.south}; }

MapBox readBox(const json& in) {
    const auto side = [&](std::size_t at) { return stagekit::checkedNumber<float>(in.at(at)); };
    return {side(0), side(1), side(2), side(3)};
}

json mapMessage(WorldDesk& desk) {
    json groups = json::array();
    for (const MarkerGroup& group : desk.markers().onMap()) {
        json& row = groups.emplace_back(markerRow(desk, group.marker));
        row["count"] = group.count;
        row["around"] = sidesOf(group.around);
    }
    return {{"type", "mapMarkers"}, {"groups", std::move(groups)}};
}

json chosenMessage(Editor& editor) {
    WorldDesk& desk = editor.desk();
    json out{{"type", "marker"}, {"marker", nullptr}};
    if (const auto& chosen = desk.markers().selected()) {
        const stagekit::WorldMarker& about = desk.markers().list()->at(*chosen);
        out["marker"] = markerRow(desk, *chosen);
        out["marker"]["id"] = about.id;
        out["marker"]["place"] = editor.world().place().axes.text(about.position);
    }
    return out;
}

json nameOf(stagekit::DetailTarget target) {
    switch (target) {
        case stagekit::DetailTarget::Marker: return "marker";
        case stagekit::DetailTarget::Model: return "model";
        case stagekit::DetailTarget::Script: return "script";
        default: return nullptr;
    }
}

json sectionsOf(const std::vector<stagekit::DetailSection>& sections) {
    json out = json::array();
    for (const stagekit::DetailSection& section : sections) {
        json rows = json::array();
        for (const stagekit::DetailRow& row : section.rows) {
            rows.push_back({{"title", row.title},
                            {"value", row.value},
                            {"target", nameOf(row.target)},
                            {"targetId", row.targetId},
                            {"certain", row.isCertain}});
        }
        out.push_back({{"id", section.id},
                       {"title", section.title},
                       {"rows", std::move(rows)},
                       {"sections", sectionsOf(section.sections)}});
    }
    return out;
}

json detailsMessage(const MarkerDetails& read) {
    json out{{"type", "markerDetails"}, {"details", nullptr}, {"script", nullptr}};
    if (const auto& found = read.sections()) {
        out["details"] = {{"reading", found->isReading},
                          {"problem", found->problem},
                          {"sections", sectionsOf(found->content)}};
    }
    if (const auto& script = read.script()) {
        out["script"] = {{"id", script->id},
                         {"reading", script->isReading},
                         {"problem", script->problem},
                         {"title", script->content.title},
                         {"language", script->content.language},
                         {"text", script->content.text}};
    }
    return out;
}

MarkerQuery readQuery(const json& in) {
    MarkerQuery out;
    out.words = in.value("words", std::string());
    if (in.contains("group")) {
        out.group = in.at("group").get<std::string>();
    }
    if (in.contains("kind")) {
        out.kind = in.at("kind").get<std::size_t>();
    }
    if (in.contains("within")) {
        out.within = readBox(in.at("within"));
    }
    out.includesHidden = in.value("includesHidden", false);
    return out;
}

void offerMarkers(Pages& pages, Editor& editor, const std::string& name) {
    auto found = std::make_shared<std::vector<MarkerId>>();
    pages.offer(name,
                {.revision = [&] { return editor.desk().markers().revision(); },
                 .search =
                     [&editor, found](const json& query) {
                         *found = editor.desk().markers().search(readQuery(query));
                         return found->size();
                     },
                 .row = [&editor, found](
                            std::size_t row) { return markerRow(editor.desk(), (*found)[row]); }});
}

void offerCounts(Pages& pages, Editor& editor) {
    auto counts = std::make_shared<std::vector<std::size_t>>();
    pages.offer("markerCounts",
                {.revision = [&] { return editor.desk().markers().revision(); },
                 .search =
                     [&editor, counts](const json& query) {
                         *counts = editor.desk().markers().countPerKind(
                             query.at("words").get<std::string>());
                         return counts->size();
                     },
                 .row = [counts](std::size_t kind) { return json((*counts)[kind]); }});
}

MarkerId readMarker(const json& in, const MarkerBook& book) {
    const auto marker = in.at("marker").get<MarkerId>();
    if (book.list() == nullptr || marker >= book.list()->size()) {
        stagekit::fail("there is no marker {}", marker);
    }
    return marker;
}

}  // namespace

void addMarkers(const UiPorts& ui, Editor& editor) {
    ui.commands.add("markerView", [&](const json& in) {
        const json& box = in.at("box");
        if (box.is_null()) {
            editor.desk().markers().hide();
        } else {
            editor.desk().markers().look(readBox(box),
                                         stagekit::checkedNumber<float>(in.at("apart")));
        }
    });
    ui.commands.add("turnMarkers", [&](const json& in) {
        editor.desk().markers().turn(in.at("kinds").get<std::vector<std::size_t>>(),
                                     in.at("on").get<bool>());
    });
    ui.commands.add("selectMarker", [&](const json& in) {
        WorldDesk& desk = editor.desk();
        const MarkerId marker = readMarker(in, desk.markers());
        editor.selection().clear();
        desk.layers().select(std::nullopt);
        if (in.value("go", false)) {
            desk.goToMarker(marker);
        } else {
            desk.markers().select(marker);
        }
    });
    ui.commands.add("goToMarker", [&](const json& in) {
        WorldDesk& desk = editor.desk();
        const auto id = in.at("id").get<std::string>();
        const auto& list = desk.markers().list();
        const auto marker = list != nullptr ? list->find(id) : std::nullopt;
        if (!marker) {
            stagekit::fail("there is no marker {}", id);
        }
        desk.goToMarker(*marker);
    });
    ui.commands.add("openMarkerScript", [&](const json& in) {
        if (editor.world().isOpen()) {
            editor.desk().markerDetails().openScript(in.at("id").get<std::string>());
        }
    });
    ui.commands.add("dropMarker",
                    [&](const json&) { editor.desk().markers().select(std::nullopt); });
    const auto withPictures = [&](unsigned revision) {
        return std::pair(revision, editor.desk().shelf().revision());
    };
    ui.feed.watch([&, withPictures] { return withPictures(editor.desk().markers().revision()); },
                  [&] { return markersMessage(editor.desk()); });
    ui.feed.watch([&, withPictures] { return withPictures(editor.desk().markers().mapRevision()); },
                  [&] { return mapMessage(editor.desk()); });
    ui.feed.watch([&, withPictures] { return withPictures(editor.desk().markers().revision()); },
                  [&] { return chosenMessage(editor); });
    ui.feed.watch([&] { return editor.desk().markerDetails().revision(); },
                  [&] { return detailsMessage(editor.desk().markerDetails()); });
    offerMarkers(ui.pages, editor, "markers");
    offerMarkers(ui.pages, editor, "markersHere");
    offerCounts(ui.pages, editor);
}

}  // namespace stageforge
