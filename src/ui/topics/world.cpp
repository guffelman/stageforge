#include "ui/topics/topics.hpp"

#include <cmath>
#include <memory>

#include "stagekit/utility/json_numbers.hpp"
#include "ui/topics/world_json.hpp"
#include "world/world_info.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

json progressMessage(const WorldStream::Progress& now) {
    return {{"type", "progress"},
            {"regions", now.regions},
            {"wanted", now.wanted},
            {"models", now.models},
            {"regionBytes", now.regionBytes},
            {"modelBytes", now.modelBytes},
            {"plantBytes", now.plantBytes},
            {"plantsLeft", now.plantsLeft},
            {"full", now.full},
            {"squeezed", now.squeezed}};
}

json worldMessage(Editor& editor) {
    json out{{"type", "world"}, {"open", editor.world().isOpen()}};
    if (!editor.world().isOpen()) {
        return out;
    }
    const WorldStream& world = editor.world();
    WorldDesk& desk = editor.desk();
    const Travel& travel = desk.travel();
    json conditions = json::array();
    for (const std::string& name : world.info().regions.conditions()) {
        conditions.push_back({{"name", name}, {"on", world.conditions().contains(name)}});
    }
    out["objects"] = world.info().regions.objects();
    out["regions"] = world.info().regions.size();
    out["spots"] = world.info().spots.size();
    out["layers"] = world.info().layers.size();
    out["models"] = desk.catalogue().index() != nullptr ? desk.catalogue().index()->size() : 0;
    out["added"] = editor.changes().count(ChangeList::Kind::Added);
    out["changed"] = editor.changes().count(ChangeList::Kind::Changed);
    out["removed"] = editor.changes().count(ChangeList::Kind::Removed);
    out["lost"] = world.lost().size();
    const PlaceAxes& axes = world.place().axes;
    out["axes"] = {axes.name(0), axes.name(1), axes.name(2)};
    out["groups"] = desk.spots().groups();
    out["conditions"] = std::move(conditions);
    out["target"] = travel.target() ? json(travel.target()->title) : json(nullptr);
    out["canGoBack"] = travel.canGoBack();
    out["canGoForward"] = travel.canGoForward();
    return out;
}

json eyeMessage(Editor& editor) {
    json out{{"type", "eye"}, {"position", nullptr}, {"place", ""}, {"area", ""}, {"yaw", 0}};
    if (editor.world().isOpen()) {
        const Camera& camera = editor.navigator().camera();
        const OpenPlace& place = editor.world().place();
        const stagekit::Vec3 eye = place.inGame(camera.eye());
        out["position"] = rounded(eye);
        out["place"] = place.axes.text(eye);
        const AreaBook& areas = editor.world().info().areas;
        const stagekit::Vec3 seen = areas.empty() ? eye : editor.desk().travel().inView();
        if (const auto here = areas.around(seen.x, seen.z)) {
            out["area"] = areas.pathOf(*here);
        }
        out["yaw"] = std::round(camera.yaw() * 100) / 100;
    }
    return out;
}

void offerSpots(Pages& pages, Editor& editor) {
    auto found = std::make_shared<std::vector<std::uint32_t>>();
    pages.offer(
        "spots",
        {.revision = [&] { return editor.desk().spots().revision(); },
         .search =
             [&editor, found](const json& query) {
                 *found = editor.desk().spots().search(query.at("words").get<std::string>(),
                                                       query.at("group").get<std::string>());
                 return found->size();
             },
         .row =
             [&editor, found](std::size_t row) {
                 const std::uint32_t at = (*found)[row];
                 const stagekit::WorldSpot& spot = editor.world().info().spots[at];
                 return json{{"spot", at},
                             {"title", spot.title},
                             {"group", spot.group},
                             {"place", editor.world().place().axes.groundText(spot.position)}};
             }});
}

}  // namespace

void addWorld(const UiPorts& ui, Editor& editor) {
    const auto inWorld = [&](auto action) {
        return [&editor, action](const json& in) {
            if (editor.world().isOpen()) {
                action(in);
            }
        };
    };
    ui.commands.add("goToSpot", inWorld([&](const json& in) {
                        editor.desk().travel().goToSpot(
                            editor.world().info().spots.at(in.at("spot").get<std::size_t>()));
                    }));
    ui.commands.add("goToPoint", inWorld([&](const json& in) {
                        editor.desk().travel().goToPoint(
                            editor.world().place().axes.read(stagekit::readVec3(in.at("numbers"))));
                    }));
    ui.commands.add("goAbove", inWorld([&](const json& in) {
                        editor.desk().travel().goAbove(stagekit::checkedNumber<float>(in.at("x")),
                                                       stagekit::checkedNumber<float>(in.at("z")));
                    }));
    ui.commands.add("goBack", inWorld([&](const json&) { editor.desk().travel().back(); }));
    ui.commands.add("goForward", inWorld([&](const json&) { editor.desk().travel().forward(); }));
    ui.commands.add("stayHere", inWorld([&](const json&) { editor.desk().travel().cancel(); }));
    ui.commands.add("condition", inWorld([&](const json& in) {
                        editor.world().turnCondition(in.at("name").get<std::string>(),
                                                     in.at("on").get<bool>());
                    }));
    ui.feed.watchSlowly([&] { return worldMessage(editor); });
    ui.feed.watchSlowly([&] { return progressMessage(editor.world().progress()); });
    ui.feed.watchSlowly([&] { return eyeMessage(editor); });
    offerSpots(ui.pages, editor);
}

}  // namespace stageforge
