#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <vector>

#include "world/map_layers.hpp"
#include "world/marker_list.hpp"

namespace stageforge {

struct MarkerGroup {
    MarkerId marker = 0;
    std::size_t count = 1;
    MapBox around;
};

class MarkerGroups {
public:
    MarkerGroups() = default;
    MarkerGroups(std::shared_ptr<const MarkerList> list, std::vector<bool> shownKinds);

    [[nodiscard]] const std::vector<MarkerGroup>& apart(float meters);
    [[nodiscard]] std::size_t shown() const { return shown_; }

private:
    [[nodiscard]] std::vector<MarkerGroup> joined(const std::vector<MarkerGroup>& from,
                                                  float meters) const;

    std::shared_ptr<const MarkerList> list_;
    std::size_t shown_ = 0;
    std::map<int, std::vector<MarkerGroup>> steps_;
};

}  // namespace stageforge
