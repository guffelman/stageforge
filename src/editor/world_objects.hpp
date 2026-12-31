#pragma once

#include <cstddef>
#include <optional>
#include <set>
#include <vector>

#include "editor/document.hpp"
#include "scene/level.hpp"
#include "world/world_stream.hpp"

namespace stageforge {

class WorldObjects {
public:
    static constexpr std::size_t kMostTaken = 5000;

    WorldObjects(Document& document, WorldStream& stream) : document_(document), stream_(stream) {}

    [[nodiscard]] ObjectId take(const StockRef& piece);
    [[nodiscard]] std::vector<ObjectId> take(const std::vector<StockRef>& pieces);
    [[nodiscard]] std::vector<ObjectId> partsOf(ObjectId id, bool whole);
    [[nodiscard]] bool hasOtherPieces(ObjectId id) const;
    void release(const std::set<ObjectId>& kept);

    [[nodiscard]] WorldStream& stream() { return stream_; }
    [[nodiscard]] std::optional<StockRef> placeOf(const Object& object) const;

private:
    Document& document_;
    WorldStream& stream_;
};

}  // namespace stageforge
