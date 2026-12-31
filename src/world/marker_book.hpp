#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "scene/place.hpp"
#include "world/errands.hpp"
#include "world/map_layers.hpp"
#include "world/marker_groups.hpp"
#include "world/marker_list.hpp"

namespace stageforge {

struct MarkerQuery {
    std::string words;
    std::optional<std::string> group;
    std::optional<std::size_t> kind;
    std::optional<MapBox> within;
    bool includesHidden = false;
};

class MarkerBook {
public:
    explicit MarkerBook(IErrands& errands) : errands_(errands) {}

    void open(const std::shared_ptr<const OpenPlace>& place);
    void close();
    void turn(const std::vector<std::size_t>& kinds, bool on);
    void look(const MapBox& box, float metersApart);
    void hide();
    void select(std::optional<MarkerId> marker);

    [[nodiscard]] const std::shared_ptr<const MarkerList>& list() const { return list_; }
    [[nodiscard]] bool isReading() const { return isReading_; }
    [[nodiscard]] const std::string& problem() const { return problem_; }
    [[nodiscard]] bool isOn(std::size_t kind) const { return on_.at(kind); }
    [[nodiscard]] const std::optional<MarkerId>& selected() const { return selected_; }
    [[nodiscard]] std::vector<MarkerGroup> onMap();
    [[nodiscard]] std::vector<MarkerId> near(const stagekit::Vec3& eye, float reach) const;
    [[nodiscard]] std::vector<MarkerId> search(const MarkerQuery& query) const;
    [[nodiscard]] std::vector<std::size_t> countPerKind(const std::string& words) const;
    [[nodiscard]] unsigned revision() const { return revision_; }
    [[nodiscard]] unsigned mapRevision() const { return mapRevision_; }

private:
    void receive(std::shared_ptr<const MarkerList> list, std::string problem);
    void regroup();

    IErrands& errands_;
    std::shared_ptr<const MarkerList> list_;
    std::vector<bool> on_;
    MarkerGroups groups_;
    std::optional<MapBox> box_;
    float metersApart_ = 1;
    std::optional<MarkerId> selected_;
    std::string problem_;
    bool isReading_ = false;
    unsigned revision_ = 0;
    unsigned mapRevision_ = 0;
};

}  // namespace stageforge
