#include "world/marker_list.hpp"

#include <cmath>
#include <utility>

namespace stageforge {
namespace {

bool isPlaced(const stagekit::WorldMarker& marker) {
    const auto& [x, y, z] = marker.position;
    return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
}

}  // namespace

MarkerList::MarkerList(std::vector<stagekit::MarkerKind> kinds,
                       std::vector<stagekit::WorldMarker> markers)
    : kinds_(std::move(kinds)), counts_(kinds_.size()) {
    std::unordered_map<std::string_view, std::size_t> known;
    for (std::size_t kind = 0; kind < kinds_.size(); ++kind) {
        known.emplace(kinds_[kind].id, kind);
    }
    markers_.reserve(markers.size());
    kindOf_.reserve(markers.size());
    for (stagekit::WorldMarker& marker : markers) {
        const auto kind = known.find(marker.kind);
        if (kind == known.end() || !isPlaced(marker)) {
            ++leftOut_;
            continue;
        }
        kindOf_.push_back(kind->second);
        ++counts_[kind->second];
        markers_.push_back(std::move(marker));
    }
    for (MarkerId marker = 0; marker < markers_.size(); ++marker) {
        const stagekit::WorldMarker& about = markers_[marker];
        const stagekit::MarkerKind& kind = kinds_[kindOf_[marker]];
        byId_.emplace(about.id, marker);
        text_.add(about.title + ' ' + kind.title + ' ' + kind.group);
    }
    text_.finish();
}

std::optional<MarkerId> MarkerList::find(std::string_view id) const {
    const auto found = byId_.find(id);
    return found != byId_.end() ? std::optional(found->second) : std::nullopt;
}

std::vector<MarkerId> MarkerList::search(std::string_view words) const { return text_.find(words); }

}  // namespace stageforge
