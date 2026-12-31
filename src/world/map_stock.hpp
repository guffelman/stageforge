#pragma once

#include <cstddef>
#include <deque>
#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "world/map_grid.hpp"

namespace stageforge {

class MapLand {
public:
    MapLand() = default;
    explicit MapLand(unsigned level);

    void add(const MapTile& tile);
    [[nodiscard]] unsigned level() const { return static_cast<unsigned>(levels_.size()) - 1; }
    [[nodiscard]] bool has(const MapTile& tile) const;
    [[nodiscard]] std::size_t count(unsigned level) const;
    [[nodiscard]] std::vector<MapTile> tiles(unsigned level) const;
    void cutTo(unsigned level) { levels_.resize(level + 1); }

private:
    std::vector<std::vector<bool>> levels_{{false}};
};

struct MapSurvey {
    MapLand land;
    std::set<MapTile> done;
};

struct SurveyWish {
    MapSquare square;
    std::filesystem::path land;
    std::filesystem::path water;
    unsigned base = 0;
    unsigned last = 0;
    bool hasSea = false;
    std::size_t disk = 0;
};

class MapStock {
public:
    void open(MapSurvey survey);
    void close();

    [[nodiscard]] bool isOpen() const { return isOpen_; }
    [[nodiscard]] unsigned level() const { return land_.level(); }
    [[nodiscard]] bool has(const MapTile& tile) const { return done_.contains(tile); }
    [[nodiscard]] bool isEdge(const MapTile& tile) const {
        return isOpen_ && tile.level == level();
    }
    [[nodiscard]] static std::string nameOf(const MapTile& tile, bool isJoined);
    [[nodiscard]] std::string nameOf(const MapTile& tile) const {
        return nameOf(tile, tile.level < level());
    }

    void add(const MapTile& tile);
    [[nodiscard]] std::size_t left() const { return left_.size() + joins_.size(); }
    [[nodiscard]] std::optional<MapTile> takeJoin();
    [[nodiscard]] std::optional<MapTile> takeNearest(const MapTile& focus);

private:
    void climb(const MapTile& tile);

    bool isOpen_ = false;
    MapLand land_;
    std::set<MapTile> done_;
    std::vector<MapTile> left_;
    std::deque<MapTile> joins_;
};

[[nodiscard]] unsigned stockLevel(const MapSquare& square, unsigned base, unsigned last);
[[nodiscard]] MapSurvey surveyOf(const SurveyWish& wish);
[[nodiscard]] std::vector<std::string> dropOthers(const std::filesystem::path& folder,
                                                  unsigned base, unsigned level);

}  // namespace stageforge
