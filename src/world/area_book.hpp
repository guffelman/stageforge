#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "stagekit/plugin/world_areas.hpp"
#include "world/map_box.hpp"
#include "world/text_index.hpp"

namespace stageforge {

using AreaId = std::uint32_t;

class AreaBook {
public:
    struct Area {
        stagekit::WorldArea about;
        std::size_t level = 0;
        std::optional<AreaId> parent;
        std::vector<AreaId> below;
        MapBox box;
        float size = 0;
    };

    AreaBook() = default;
    AreaBook(std::vector<stagekit::AreaLevel> levels, std::vector<stagekit::WorldArea> areas);

    [[nodiscard]] bool empty() const { return areas_.empty(); }
    [[nodiscard]] const std::vector<stagekit::AreaLevel>& levels() const { return levels_; }
    [[nodiscard]] const std::vector<Area>& all() const { return areas_; }
    [[nodiscard]] const Area& at(AreaId area) const { return areas_.at(area); }
    [[nodiscard]] const std::vector<AreaId>& top() const { return top_; }
    [[nodiscard]] std::optional<AreaId> find(std::string_view id) const;
    [[nodiscard]] std::optional<AreaId> around(float x, float z) const;
    [[nodiscard]] std::optional<AreaId> of(std::string_view id,
                                           const stagekit::Vec3& position) const;
    [[nodiscard]] std::string pathOf(AreaId area) const;
    [[nodiscard]] std::vector<AreaId> search(std::string_view words) const {
        return text_.find(words);
    }

private:
    [[nodiscard]] bool isAbove(AreaId area, AreaId other) const;
    void linkParents();

    std::vector<stagekit::AreaLevel> levels_;
    std::vector<Area> areas_;
    std::vector<AreaId> top_;
    std::unordered_map<std::string, AreaId> ids_;
    TextIndex text_;
};

}  // namespace stageforge
