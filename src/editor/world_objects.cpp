#include "editor/world_objects.hpp"

#include <algorithm>

#include "scene/building.hpp"
#include "stagekit/utility/error.hpp"
#include "world/world_info.hpp"
#include "world/world_picker.hpp"

namespace stageforge {

ObjectId WorldObjects::take(const StockRef& piece) { return take(std::vector{piece}).front(); }

std::vector<ObjectId> WorldObjects::take(const std::vector<StockRef>& pieces) {
    if (pieces.size() > kMostTaken) {
        stagekit::fail("that is {} objects, select {} or fewer at once", pieces.size(), kMostTaken);
    }
    std::vector<stagekit::PlacedObject> stock;
    for (const StockRef& piece : pieces) {
        stock.push_back(*stream_.object(piece));
        stock.back().region = stream_.info().regions.at(piece.region).id;
    }
    const std::vector<ObjectId> out = document_.take(stock);
    for (std::size_t at = 0; at < out.size(); ++at) {
        if (const LiveThings::Piece* live = stream_.live().find(stock[at].id)) {
            document_.standAt(out[at], live->stand);
        }
    }
    return out;
}

std::optional<StockRef> WorldObjects::placeOf(const Object& object) const {
    return object.isStockProp() ? stream_.find(object.prop->region, object.prop->id) : std::nullopt;
}

bool WorldObjects::hasOtherPieces(ObjectId id) const {
    const Object* object = document_.scene().find(id);
    if (object == nullptr || !stream_.isOpen()) {
        return false;
    }
    const std::vector<ObjectId> taken = stageforge::partsOf(document_.scene(), id, true);
    if (std::ranges::any_of(taken, [&](ObjectId other) {
            return other != id && document_.scene().find(other)->prop->nearest == 0;
        })) {
        return true;
    }
    const auto place = placeOf(*object);
    return place && std::ranges::any_of(wholeOf(stream_, *place), [&](const StockRef& piece) {
               return piece != *place && stream_.object(piece)->nearest == 0 &&
                      !document_.taken().find(stream_.object(piece)->id);
           });
}

std::vector<ObjectId> WorldObjects::partsOf(ObjectId id, bool whole) {
    if (!stream_.isOpen()) {
        return stageforge::partsOf(document_.scene(), id, whole);
    }
    if (!whole && hasOtherPieces(id)) {
        return {id};
    }
    std::vector<ObjectId> out = stageforge::partsOf(document_.scene(), id, true);
    const Object* object = document_.scene().find(id);
    const auto place = object != nullptr ? placeOf(*object) : std::nullopt;
    if (!place) {
        return out;
    }
    std::vector<StockRef> others = wholeOf(stream_, *place);
    std::erase_if(others, [&](const StockRef& piece) {
        return document_.taken().find(stream_.object(piece)->id).has_value();
    });
    const std::vector<ObjectId> taken = take(others);
    out.insert(out.begin(), taken.begin(), taken.end());
    return out;
}

void WorldObjects::release(const std::set<ObjectId>& kept) {
    if (stream_.isOpen()) {
        document_.release(kept);
    }
}

}  // namespace stageforge
