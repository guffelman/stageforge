#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "scene/place.hpp"
#include "world/area_book.hpp"
#include "world/marker_list.hpp"

namespace stageforge {

class AreaTree {
public:
    enum class Type : std::uint8_t { World, Area, Group, Spot, Marker };
    struct Group {
        std::string title;
        Type holds = Type::Spot;
        std::vector<std::uint32_t> things;
    };
    struct Row {
        Type type = Type::World;
        std::uint32_t id = 0;
        std::uint32_t group = 0;
        unsigned depth = 0;
    };

    void open(const std::shared_ptr<const OpenPlace>& place);
    void close();
    void follow(const std::shared_ptr<const MarkerList>& markers);
    void search(const std::string& words);
    void turn(const std::string& key);
    void select(std::optional<AreaId> area);

    [[nodiscard]] const std::vector<Row>& rows() const { return rows_; }
    [[nodiscard]] const Group& group(const Row& row) const {
        return contents_.at(row.id).groups.at(row.group);
    }
    [[nodiscard]] std::size_t count(const Row& row) const;
    [[nodiscard]] std::size_t countIn(AreaId area) const { return contents_.at(area).all; }
    [[nodiscard]] bool isOpen(const Row& row) const;
    [[nodiscard]] std::string keyOf(const Row& row) const;
    [[nodiscard]] const std::optional<AreaId>& selected() const { return selected_; }
    [[nodiscard]] std::optional<std::size_t> shown() const { return shown_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    struct Contents {
        std::vector<Group> groups;
        std::size_t all = 0;
        bool isShown = true;
    };

    void gather();
    void put(std::optional<AreaId> area, const std::string& group, Type holds, std::uint32_t thing);
    void showFound(const std::vector<AreaId>& areas);
    void lay();
    void layInside(std::uint32_t at, const std::vector<AreaId>& below, unsigned depth);
    [[nodiscard]] std::uint32_t world() const {
        return static_cast<std::uint32_t>(contents_.size() - 1);
    }

    std::shared_ptr<const OpenPlace> place_;
    std::shared_ptr<const MarkerList> markers_;
    std::string words_;
    std::vector<Contents> contents_;
    std::set<std::string, std::less<>> open_;
    std::set<std::string, std::less<>> turned_;
    std::vector<Row> rows_;
    std::optional<AreaId> selected_;
    std::optional<std::size_t> shown_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
