#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "stagekit/plugin/world_markers.hpp"
#include "world/text_index.hpp"

namespace stageforge {

using MarkerId = std::uint32_t;

class MarkerList {
public:
    MarkerList(std::vector<stagekit::MarkerKind> kinds, std::vector<stagekit::WorldMarker> markers);

    MarkerList(const MarkerList&) = delete;
    MarkerList& operator=(const MarkerList&) = delete;

    [[nodiscard]] const std::vector<stagekit::MarkerKind>& kinds() const { return kinds_; }
    [[nodiscard]] const stagekit::MarkerKind& kind(std::size_t kind) const {
        return kinds_.at(kind);
    }
    [[nodiscard]] std::size_t size() const { return markers_.size(); }
    [[nodiscard]] const stagekit::WorldMarker& at(MarkerId marker) const {
        return markers_.at(marker);
    }
    [[nodiscard]] std::size_t kindOf(MarkerId marker) const { return kindOf_.at(marker); }
    [[nodiscard]] std::size_t count(std::size_t kind) const { return counts_.at(kind); }
    [[nodiscard]] std::size_t leftOut() const { return leftOut_; }
    [[nodiscard]] std::optional<MarkerId> find(std::string_view id) const;
    [[nodiscard]] std::vector<MarkerId> search(std::string_view words) const;

private:
    std::vector<stagekit::MarkerKind> kinds_;
    std::vector<stagekit::WorldMarker> markers_;
    std::vector<std::size_t> kindOf_;
    std::vector<std::size_t> counts_;
    std::unordered_map<std::string_view, MarkerId> byId_;
    TextIndex text_;
    std::size_t leftOut_ = 0;
};

}  // namespace stageforge
