#include "world/map_edits.hpp"

#include <algorithm>
#include <bit>
#include <string_view>
#include <unordered_map>
#include <utility>

#include "scene/own_look.hpp"
#include "utility/hash.hpp"

namespace stageforge {
namespace {

using stagekit::PlacedObject;

constexpr stagekit::Vec3 kUnknownReach{20, 20, 20};

stagekit::Bounds boundsOf(const PlacedObject& object, const AssetIndex& models) {
    const auto entry = models.find(object.model);
    if (!entry) {
        return {kUnknownReach * -1, kUnknownReach};
    }
    const stagekit::Vec3 size = models.at(*entry).size;
    return {size * -0.5F, size * 0.5F};
}

std::uint64_t contentOf(const PlacedObject& object) {
    Hash hash;
    hash.add(object.model).add(object.model.size()).add(object.variation);
    const auto add = [&](float number) { hash.add(std::bit_cast<std::uint32_t>(number)); };
    for (const stagekit::Vec3& row : {object.position, object.scale}) {
        add(row.x);
        add(row.y);
        add(row.z);
    }
    for (const float part : object.turn) {
        add(part);
    }
    for (const float part : ownLook(object)) {
        add(part);
    }
    return hash.value();
}

bool shows(const MapThing& thing, const MapLens& lens) {
    const float distance = lens.modelsFrom(lens.distance);
    return isOnMap(thing, lens) && thing.nearest <= distance &&
           (thing.parent == 0 || distance < thing.farthest);
}

}  // namespace

std::vector<MapEdit> mapEditsFrom(const stagekit::PlaceEdits& edits,
                                  const std::vector<PlacedObject>& originals,
                                  const AssetIndex& models, const OpenPlace& open) {
    std::unordered_map<std::string_view, const PlacedObject*> stock;
    for (const PlacedObject& object : originals) {
        stock.emplace(object.id, &object);
    }
    std::vector<MapEdit> out;
    const auto place = [&](const PlacedObject& object, bool isLeft) {
        MapEdit edit{.key = Hash().add(object.id).value(), .stock = 0, .before = {}, .after = {}};
        if (const auto found = stock.find(object.id); found != stock.end()) {
            edit.stock = keyOf(object.id);
            edit.before.push_back(
                thingFrom(*found->second, boundsOf(*found->second, models), open));
        }
        if (isLeft) {
            edit.key = Hash().add(edit.key).add(contentOf(object)).value();
            edit.after.push_back(thingFrom(object, boundsOf(object, models), open));
        }
        out.push_back(std::move(edit));
    };
    for (const auto* list : {&edits.added, &edits.changed}) {
        for (const PlacedObject& object : *list) {
            place(object, true);
        }
    }
    for (const PlacedObject& object : edits.removed) {
        place(object, false);
    }
    return out;
}

TileEdits editsOn(const std::vector<MapEdit>& edits, const MapLens& lens) {
    TileEdits out;
    Hash hash;
    for (const MapEdit& edit : edits) {
        const bool wasHere = std::ranges::any_of(
            edit.before, [&](const MapThing& thing) { return shows(thing, lens); });
        bool isHere = false;
        for (const MapThing& thing : edit.after) {
            if (shows(thing, lens)) {
                out.added.push_back(thing);
                isHere = true;
            }
        }
        if (wasHere) {
            out.gone.insert(edit.stock);
        }
        if (wasHere || isHere) {
            hash.add(edit.key);
        }
    }
    out.key = out.gone.empty() && out.added.empty() ? 0 : hash.value();
    return out;
}

}  // namespace stageforge
