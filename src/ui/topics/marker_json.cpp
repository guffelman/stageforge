#include "ui/topics/marker_json.hpp"

#include <utility>

#include "ui/topics/world_json.hpp"

namespace stageforge {

using nlohmann::json;

json fileOrNull(std::optional<std::string> file) {
    return file ? json(std::move(*file)) : json(nullptr);
}

json markerRow(WorldDesk& desk, MarkerId marker) {
    const MarkerList& list = *desk.markers().list();
    const stagekit::WorldMarker& about = list.at(marker);
    return {{"marker", marker},
            {"kind", list.kindOf(marker)},
            {"title", about.title.empty() ? list.kind(list.kindOf(marker)).title : about.title},
            {"file", fileOrNull(desk.markerPictures().ofMarker(list, marker))},
            {"position", rounded(about.position)}};
}

}  // namespace stageforge
