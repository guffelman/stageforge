#include "ui/topics/topics.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "stagekit/utility/json_numbers.hpp"
#include "ui/topics/world_json.hpp"
#include "world/world_info.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

AssetQuery readQuery(const json& in) {
    return {in.at("words").get<std::string>(), in.at("kind").get<std::string>(),
            in.at("area").get<std::string>(), in.at("tag").get<std::string>()};
}

void offerAssets(Pages& pages, Editor& editor) {
    auto found = std::make_shared<std::vector<EntryId>>();
    pages.offer("assets",
                {.revision = [&] { return editor.desk().catalogue().revision(); },
                 .search =
                     [&editor, found](const json& query) {
                         const auto& index = editor.desk().catalogue().index();
                         *found = index != nullptr ? index->search(readQuery(query))
                                                   : std::vector<EntryId>();
                         return found->size();
                     },
                 .row =
                     [&editor, found](std::size_t row) {
                         WorldDesk& desk = editor.desk();
                         const EntryId entry = (*found)[row];
                         const std::string_view model = desk.catalogue().index()->at(entry).id;
                         json out = modelToJson(editor, model);
                         out["model"] = model;
                         out["picture"] = desk.pictures().fileOf(entry);
                         out["state"] = static_cast<int>(desk.pictures().state(entry));
                         return out;
                     },
                 .look =
                     [&editor, found](std::size_t from, std::size_t to) {
                         const auto first = found->begin() + static_cast<std::ptrdiff_t>(from);
                         const auto last = found->begin() + static_cast<std::ptrdiff_t>(to);
                         editor.desk().pictures().look({first, last});
                     },
                 .whileShown = nullptr,
                 .closed = [&] { editor.desk().pictures().look({}); }});
}

const std::vector<AssetIndex::Facet>& facetsOf(const AssetIndex& index, const std::string& of) {
    const AssetIndex::Facets& facets = index.facets();
    return of == "kind" ? facets.kinds : of == "area" ? facets.areas : facets.tags;
}

std::string titleOf(const Editor& editor, const std::string& of, const std::string& name) {
    if (of == "area") {
        const AreaBook& areas = editor.world().info().areas;
        const auto area = areas.find(name);
        return area ? areas.at(*area).about.title : name;
    }
    const auto& kinds = editor.desk().catalogue().kinds();
    const auto kind =
        of == "kind" ? std::ranges::find(kinds, name, &stagekit::ModelKind::id) : kinds.end();
    return kind != kinds.end() ? kind->title : name;
}

std::string iconOf(const WorldCatalogue& catalogue, const std::string& of,
                   const std::string& name) {
    const auto& kinds = catalogue.kinds();
    const auto kind =
        of == "kind" ? std::ranges::find(kinds, name, &stagekit::ModelKind::id) : kinds.end();
    return kind != kinds.end() ? kind->icon : std::string();
}

bool holds(const std::string& text, const std::string& words) {
    const auto same = [](unsigned char a, unsigned char b) {
        return std::tolower(a) == std::tolower(b);
    };
    return !std::ranges::search(text, words, same).empty() || words.empty();
}

void offerFacets(Pages& pages, Editor& editor) {
    auto found = std::make_shared<std::vector<json>>();
    pages.offer("facets",
                {.revision = [&] { return editor.desk().catalogue().revision(); },
                 .search =
                     [&editor, found](const json& query) {
                         const WorldCatalogue& catalogue = editor.desk().catalogue();
                         const auto of = query.at("of").get<std::string>();
                         const auto words = query.at("words").get<std::string>();
                         found->clear();
                         if (catalogue.index() == nullptr) {
                             return found->size();
                         }
                         for (const AssetIndex::Facet& facet : facetsOf(*catalogue.index(), of)) {
                             const std::string title = titleOf(editor, of, facet.name);
                             if (!facet.name.empty() && holds(title, words)) {
                                 found->push_back({{"name", facet.name},
                                                   {"title", title},
                                                   {"icon", iconOf(catalogue, of, facet.name)},
                                                   {"count", facet.entries.size()}});
                             }
                         }
                         std::ranges::stable_sort(
                             *found, std::ranges::greater(),
                             [](const json& row) { return row.at("count").get<std::size_t>(); });
                         return found->size();
                     },
                 .row = [found](std::size_t row) { return (*found)[row]; }});
}

json usesMessage(const Editor& editor) {
    const UseFinder& uses = editor.desk().uses();
    const UsageIndex& usage = editor.desk().usage();
    return {{"type", "uses"},
            {"model", uses.model()},
            {"count", uses.count()},
            {"listed", uses.nearest().size()},
            {"ready", usage.state() == UsageIndex::State::Ready},
            {"done", usage.done()},
            {"total", usage.total()},
            {"unread", usage.unread()}};
}

std::string areaAt(const Editor& editor, const stagekit::Vec3& position) {
    const AreaBook& areas = editor.world().info().areas;
    const auto area = areas.around(position.x, position.z);
    return area ? areas.at(*area).about.title : std::string();
}

void offerUses(Pages& pages, Editor& editor) {
    pages.offer("uses",
                {.revision = [&] { return editor.desk().uses().revision(); },
                 .search = [&](const json&) { return editor.desk().uses().nearest().size(); },
                 .row =
                     [&](std::size_t row) {
                         const FoundUse& use = editor.desk().uses().nearest()[row];
                         return json{
                             {"use", row},
                             {"object", use.id},
                             {"region", editor.world().info().regions.at(use.region).id},
                             {"position", rounded(use.position)},
                             {"place", editor.world().place().axes.groundText(use.position)},
                             {"area", areaAt(editor, use.position)},
                             {"distance", std::round(use.distance)}};
                     }});
}

float sizeOf(const Editor& editor, const std::string& model) {
    const auto& index = editor.desk().catalogue().index();
    const auto entry = index != nullptr ? index->find(model) : std::nullopt;
    return entry ? stagekit::length(index->at(*entry).size) : 0;
}

}  // namespace

void addWorldAssets(const UiPorts& ui, Editor& editor) {
    ui.commands.add("showUses", [&](const json& in) {
        if (editor.world().isOpen()) {
            const stagekit::Vec3 eye =
                editor.world().place().inGame(editor.navigator().camera().eye());
            editor.desk().uses().look(in.at("model").get<std::string>(), eye);
        }
    });
    ui.commands.add("stopUses", [&](const json&) { editor.desk().uses().stop(); });
    ui.commands.add("goToObject", [&](const json& in) {
        if (editor.world().isOpen()) {
            const auto model = in.at("model").get<std::string>();
            editor.desk().goToObject(
                {in.at("region").get<std::string>(), in.at("object").get<std::string>(), false},
                std::string(editor.desk().catalogue().titleOf(model)),
                stagekit::readVec3(in.at("position")), sizeOf(editor, model));
        }
    });
    ui.feed.watch([&] { return usesMessage(editor); });
    offerAssets(ui.pages, editor);
    offerFacets(ui.pages, editor);
    offerUses(ui.pages, editor);
}

}  // namespace stageforge
