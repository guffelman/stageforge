#include "ui/topics/topics.hpp"

#include <algorithm>
#include <cmath>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "ui/topics/object_json.hpp"
#include "ui/topics/world_json.hpp"
#include "world/world_info.hpp"
#include "world/world_picker.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr float kAnyAspect = 1.6F;

json told(ChangeList::Kind kind) {
    switch (kind) {
        case ChangeList::Kind::Added: return "added";
        case ChangeList::Kind::Changed: return "changed";
        case ChangeList::Kind::Removed: return "removed";
    }
    return nullptr;
}

json changeRow(const Editor& editor, const ChangeList::Entry& entry) {
    const WorldCatalogue& catalogue = editor.desk().catalogue();
    const Object& object = ChangeList::objectOf(editor.document(), entry);
    const auto& place = editor.document().place();
    return {
        {"type", "change"},
        {"id", entry.id},
        {"told", told(entry.kind)},
        {"lost", object.isStockProp() && editor.world().lost().contains(object.prop->id)},
        {"title", catalogue.titleOf(object.model)},
        {"kind", kindToJson(catalogue, object.model)},
        {"position", rounded(place != nullptr ? place->inGame(object.position) : object.position)}};
}

const stagekit::ModelKind* kindNamed(const Editor& editor, const std::string& id) {
    const auto& kinds = editor.desk().catalogue().kinds();
    const auto found = std::ranges::find(kinds, id, &stagekit::ModelKind::id);
    return found != kinds.end() ? &*found : nullptr;
}

json pieceRow(const Editor& editor, const Outline::Group& group, const StockRef& ref,
              const char* type) {
    const stagekit::ModelKind* kind = kindNamed(editor, group.kind);
    const stagekit::PlacedObject& object = editor.desk().outline().object(ref);
    return {{"type", type},
            {"region", editor.world().info().regions.at(ref.region).id},
            {"object", object.id},
            {"whole", object.whole},
            {"icon", kind != nullptr ? kind->icon : ""},
            {"title", editor.desk().catalogue().titleOf(object.model)}};
}

json itemRow(const Editor& editor, const Outline& outline, const Outline::Line& line) {
    const Outline::Item& item = outline.item(line);
    json out = pieceRow(editor, outline.found().groups[line.group], item.pieces.front(), "item");
    out["count"] = item.pieces.size();
    if (item.pieces.size() > 1) {
        if (std::string title = outline.wholeTitle(item); !title.empty()) {
            out["title"] = std::move(title);
        }
    }
    out["distance"] = std::round(std::fmax(item.distance, 0.0F) / kUnitsPerMeter);
    out["key"] = Outline::keyOf(item);
    out["open"] = item.pieces.size() > 1 && outline.isOpen(Outline::keyOf(item));
    return out;
}

json groupRow(const Editor& editor, const Outline& outline, const Outline::Line& line) {
    const Outline::Group& group = outline.found().groups[line.group];
    const stagekit::ModelKind* kind = kindNamed(editor, group.kind);
    return {{"type", "group"},
            {"key", Outline::keyOf(group)},
            {"title", kind != nullptr ? kind->title : group.kind},
            {"icon", kind != nullptr ? kind->icon : ""},
            {"count", group.items.size()},
            {"open", outline.isOpen(Outline::keyOf(group))}};
}

json rowOf(Editor& editor, const std::vector<std::uint32_t>& changes, std::size_t row) {
    const Outline& outline = editor.desk().outline();
    const Outline::Line& line = outline.lines()[row];
    switch (line.type) {
        case Outline::Type::Changes:
            return {{"type", "changes"},
                    {"key", Outline::kChanges},
                    {"title", "Your changes"},
                    {"count", changes.size()},
                    {"open", outline.isOpen(std::string(Outline::kChanges))}};
        case Outline::Type::Change:
            return changeRow(editor, editor.changes().entries()[changes[line.item]]);
        case Outline::Type::Group: return groupRow(editor, outline, line);
        case Outline::Type::Item: return itemRow(editor, outline, line);
        case Outline::Type::Piece:
            return pieceRow(editor, outline.found().groups[line.group],
                            outline.item(line).pieces[line.piece], "piece");
    }
    return nullptr;
}

struct Picked {
    std::set<ObjectId> ids;
    std::string whole;
};

void revealPicked(Editor& editor, Picked& picked) {
    if (picked.ids == editor.selection().ids()) {
        return;
    }
    picked = {editor.selection().ids(), {}};
    const std::vector<const Object*> objects = editor.selection().objects();
    if (objects.empty() || !objects.front()->isProp()) {
        return;
    }
    const auto& prop = *objects.front()->prop;
    const bool isOne = objects.size() == 1;
    const bool isWhole =
        !isOne && !prop.whole.empty() && std::ranges::all_of(objects, [&](const Object* object) {
            return object->isProp() && object->prop->whole == prop.whole;
        });
    if (isWhole) {
        picked.whole = prop.whole;
    }
    if (const auto ref = editor.world().find(prop.region, prop.id); ref && (isOne || isWhole)) {
        editor.desk().outline().reveal(*ref, isWhole);
    }
}

void offerOutline(Pages& pages, Editor& editor, const std::optional<Area>& area,
                  const std::shared_ptr<Picked>& picked) {
    auto changes = std::make_shared<std::vector<std::uint32_t>>();
    pages.offer(
        "outline",
        {.revision =
             [&] { return editor.desk().outline().revision() + editor.changes().revision(); },
         .search =
             [&editor, changes](const json& query) {
                 const auto words = query.at("words").get<std::string>();
                 *changes = editor.changes().search(editor.document(), words);
                 editor.desk().outline().search(words, changes->size());
                 return editor.desk().outline().lines().size();
             },
         .row = [&editor, changes](std::size_t row) { return rowOf(editor, *changes, row); },
         .look = nullptr,
         .whileShown =
             [&, picked] {
                 revealPicked(editor, *picked);
                 editor.desk().outline().watch(
                     editor.navigator().camera().view(area ? area->aspect() : kAnyAspect));
             }});
}

void offerChanges(Pages& pages, Editor& editor) {
    auto found = std::make_shared<std::vector<std::uint32_t>>();
    pages.offer("changes", {.revision = [&] { return editor.changes().revision(); },
                            .search =
                                [&editor, found](const json& query) {
                                    *found = editor.changes().search(
                                        editor.document(), query.at("words").get<std::string>());
                                    return found->size();
                                },
                            .row =
                                [&editor, found](std::size_t row) {
                                    return changeRow(editor,
                                                     editor.changes().entries()[(*found)[row]]);
                                }});
}

std::string buildingOf(const Editor& editor) {
    std::vector<std::string_view> titles;
    std::string_view whole;
    for (const Object* object : editor.selection().objects()) {
        if (!object->isProp() || object->prop->whole.empty() ||
            (!whole.empty() && object->prop->whole != whole)) {
            return {};
        }
        whole = object->prop->whole;
        titles.push_back(editor.desk().catalogue().titleOf(object->model));
    }
    return sharedTitle(titles);
}

std::vector<json> partsOf(const Editor& editor) {
    std::vector<json> out;
    const WorldCatalogue& catalogue = editor.desk().catalogue();
    const std::string building = buildingOf(editor);
    for (const Object* object : editor.selection().objects()) {
        if (object->isProp()) {
            out.push_back({{"id", object->id},
                           {"title", catalogue.titleOf(object->model)},
                           {"model", object->model},
                           {"kind", kindToJson(catalogue, object->model)},
                           {"building", building},
                           {"change", changeOf(*object, editor.document())}});
        }
    }
    return out;
}

void offerPieces(Pages& pages, Editor& editor) {
    struct Seen {
        std::set<ObjectId> ids;
        unsigned revision = 0;
    };
    auto seen = std::make_shared<Seen>();
    auto found = std::make_shared<std::vector<json>>();
    pages.offer("pieces", {.revision =
                               [&editor, seen] {
                                   if (seen->ids != editor.selection().ids()) {
                                       seen->ids = editor.selection().ids();
                                       ++seen->revision;
                                   }
                                   return seen->revision;
                               },
                           .search =
                               [&editor, found](const json&) {
                                   *found = partsOf(editor);
                                   return found->size();
                               },
                           .row = [found](std::size_t row) { return (*found)[row]; }});
}

void pickRow(Editor& editor, const json& in) {
    const WorldStream& world = editor.world();
    const auto ref =
        world.find(in.at("region").get<std::string>(), in.at("object").get<std::string>());
    if (!ref) {
        return;
    }
    const ObjectId id = editor.objects().take(*ref);
    const std::vector<ObjectId> parts = editor.objects().partsOf(id, in.at("whole").get<bool>());
    if (in.value("add", false)) {
        editor.selection().toggle(parts);
    } else {
        editor.selection().set(parts);
    }
    if (in.value("frame", false)) {
        editor.navigator().frameSelected();
    }
}

}  // namespace

void addOutline(const UiPorts& ui, Editor& editor, const std::optional<Area>& area) {
    ui.commands.add("turnOutline", [&](const json& in) {
        editor.desk().outline().turn(in.at("key").get<std::string>());
    });
    ui.commands.add("pickRow", [&](const json& in) { pickRow(editor, in); });
    ui.commands.add("pickPiece",
                    [&](const json& in) { editor.selection().set(in.at("id").get<ObjectId>()); });
    ui.commands.add("goToChange", [&](const json& in) {
        const auto id = in.at("id").get<ObjectId>();
        const Object* now = editor.scene().find(id);
        const Object* object = now != nullptr ? now : editor.document().original().find(id);
        const auto& place = editor.document().place();
        if (object != nullptr && place != nullptr && editor.world().isOpen()) {
            const auto size = place->sizes.find(object->model);
            const stagekit::Bounds box = editor.view().boundsOf({object});
            editor.desk().travel().goToThing(
                std::string(editor.desk().catalogue().titleOf(object->model)),
                place->inGame(object->position),
                size != place->sizes.end() ? stagekit::length(size->second.size())
                                           : stagekit::length(box.size()) / kUnitsPerMeter);
            if (now != nullptr) {
                editor.selection().set(id);
            }
        }
    });
    ui.commands.add("putAllBack", [&](const json&) {
        std::vector<ObjectId> ids;
        for (const ChangeList::Entry& entry : editor.changes().entries()) {
            ids.push_back(entry.id);
        }
        editor.document().putBack(ids);
    });
    const auto picked = std::make_shared<Picked>();
    ui.feed.watch([&, picked]() -> json {
        const auto row = editor.desk().outline().revealed();
        return {{"type", "outlineRow"},
                {"row", row ? json(*row) : json(nullptr)},
                {"whole", picked->whole}};
    });
    offerOutline(ui.pages, editor, area, picked);
    offerChanges(ui.pages, editor);
    offerPieces(ui.pages, editor);
}

}  // namespace stageforge
