#include "scene/place_edits.hpp"

#include <map>
#include <ranges>
#include <string_view>
#include <utility>

namespace stageforge {

stagekit::PlaceEdits editsBetween(const Scene& original, const Scene& now, const OpenPlace& open) {
    stagekit::PlaceEdits out;
    for (const auto& [id, object] : now.objects()) {
        const Object* before = original.find(id);
        if (before == nullptr) {
            out.added.push_back(placedFrom(object, open));
        } else if (*before != object) {
            out.changed.push_back(placedFrom(object, open));
        }
    }
    for (const auto& [id, object] : original.objects()) {
        if (now.find(id) == nullptr) {
            out.removed.push_back(placedFrom(object, open));
        }
    }
    return out;
}

StockEdits readStockEdits(const Scene& original, const stagekit::PlaceEdits& edits,
                          const OpenPlace& open) {
    std::map<std::string_view, const Object*> stock;
    for (const Object& object : std::views::values(original.objects())) {
        stock.emplace(object.prop->id, &object);
    }
    StockEdits out;
    const auto find = [&](const stagekit::PlacedObject& edited) -> const Object* {
        const auto found = stock.find(edited.id);
        if (found != stock.end() && found->second->model == edited.model) {
            return found->second;
        }
        ++out.lost;
        return nullptr;
    };
    for (const stagekit::PlacedObject& edited : edits.changed) {
        if (const Object* object = find(edited)) {
            Object after = propFrom(edited, open);
            after.id = object->id;
            after.file = object->file;
            after.prop = object->prop;
            out.change.before.push_back(*object);
            out.change.after.push_back(std::move(after));
        }
    }
    for (const stagekit::PlacedObject& edited : edits.removed) {
        if (const Object* object = find(edited)) {
            out.change.before.push_back(*object);
        }
    }
    return out;
}

}  // namespace stageforge
