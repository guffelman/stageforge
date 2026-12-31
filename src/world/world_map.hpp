#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "world/map_edits.hpp"
#include "world/map_grid.hpp"
#include "world/map_painting.hpp"
#include "world/map_stock.hpp"
#include "world/picture_shelf.hpp"

namespace stageforge {

class WorldMap {
public:
    static constexpr unsigned kBaseLevel = 3;
    static constexpr std::size_t kMostTiles = 400;

    struct Shown {
        MapTile tile;
        std::string file;
    };
    struct Sea {
        MapSquare square;
        std::string file;
    };
    struct Progress {
        std::size_t done = 0;
        std::size_t all = 0;
        std::size_t waiting = 0;
        std::size_t later = 0;
        std::size_t failed = 0;
        std::size_t missing = 0;
        std::string problem;
        bool operator==(const Progress&) const = default;
    };

    WorldMap(IErrands& errands, PictureShelf& shelf) : errands_(errands), shelf_(shelf) {}

    void setMemory(std::size_t bytes) { memory_ = bytes; }
    void setQuiet(bool isQuiet) { isQuiet_ = isQuiet; }
    void open(std::shared_ptr<const OpenPlace> place);
    void close();
    void look(std::vector<MapTile> nearestFirst, std::size_t onScreen);
    void setEdits(std::vector<MapEdit> edits);
    void update();

    [[nodiscard]] const std::optional<MapSquare>& square() const { return square_; }
    [[nodiscard]] std::optional<Sea> sea() const;
    [[nodiscard]] unsigned lastLevel() const;
    [[nodiscard]] std::vector<Shown> tiles() const;
    [[nodiscard]] Progress progress() const;
    [[nodiscard]] std::size_t modelsLoaded() const;
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    using State = PictureShelf::State;
    struct Sets {
        std::string land;
        std::string water;
    };
    struct Names {
        std::string land;
        std::string water;

        [[nodiscard]] bool has(const std::string& file) const {
            return file == land || file == water;
        }
    };
    struct Record {
        std::string file;
        std::string shown;
        std::uint64_t edits = 0;
        State state = State::None;
        std::shared_ptr<MapPainting> painting;
        bool isRunning = false;
        bool isForLater = false;
    };

    void start(const MapSquare& square, Sets sets, Sets older);
    void dropOlder();
    void paintSea();
    [[nodiscard]] std::string seaFile() const;
    void begin();
    void survey();
    void dropStock(unsigned level);
    [[nodiscard]] Names keptNames(const Sets& sets, const std::string& name) const;
    [[nodiscard]] Names namesOf(const MapTile& tile, std::uint64_t edits) const;
    [[nodiscard]] const std::string& readyOf(const Names& names) const;
    [[nodiscard]] bool isStray(const MapTile& tile, const std::string& file) const;
    void stocked(const MapTile& tile, const std::string& file, State state);
    [[nodiscard]] bool isSurveyDue() const;
    [[nodiscard]] bool isViewWaiting() const;
    [[nodiscard]] std::string fileOf(const MapTile& tile, std::uint64_t edits) const;
    [[nodiscard]] std::string draftOf(const Names& names) const;
    void name(const MapTile& tile, Record& record);
    void refresh();
    bool add(const MapTile& tile);
    void forget(const std::set<MapTile>& standIns);
    [[nodiscard]] std::uint64_t keyOf(const MapTile& tile) const;
    [[nodiscard]] std::optional<MapTile> next();
    [[nodiscard]] std::optional<MapTile> nextStarted() const;
    [[nodiscard]] std::optional<MapTile> nextStock();
    [[nodiscard]] std::optional<MapTile> nextDeeper();
    [[nodiscard]] unsigned shownLevel(MapTile tile) const;
    [[nodiscard]] MapTile firstStepTo(const MapTile& tile) const;
    [[nodiscard]] bool isShared(const MapTile& step) const;
    [[nodiscard]] MapTile stepTo(const MapTile& tile) const;
    [[nodiscard]] std::optional<MapTile> nextOnScreen() const;
    [[nodiscard]] std::optional<MapTile> nextBase() const;
    [[nodiscard]] std::optional<MapTile> nextFine(std::size_t from, std::size_t to) const;
    [[nodiscard]] bool isAsked(const MapTile& tile) const;
    [[nodiscard]] bool isUseful(const MapTile& tile, const Record& record) const;
    [[nodiscard]] bool canJoin(const MapTile& tile) const;
    [[nodiscard]] bool isOpen(const MapTile& tile) const;
    [[nodiscard]] const Record* find(const MapTile& tile) const;
    void cast();
    void stall(std::string problem);
    void join(const MapTile& tile);
    void joinStock(const MapTile& tile);
    void paint(const MapTile& tile);
    void finish(const MapTile& tile, const std::string& asked, const std::string& made, State state,
                bool isDraft, std::shared_ptr<MapPainting> unfinished = nullptr);
    [[nodiscard]] bool isStuck(const MapTile& tile) const {
        return isStalled_ && tile.level <= kBaseLevel;
    }
    void tell();

    IErrands& errands_;
    PictureShelf& shelf_;
    std::size_t memory_ = std::size_t{128} << 20U;
    std::optional<MapSquare> square_;
    Sets sets_;
    Sets older_;
    MapSupplies supplies_;
    std::shared_ptr<MapCasting> casting_;
    bool isCast_ = false;
    bool isStalled_ = false;
    std::string problem_;
    bool hasSea_ = false;
    MapStock stock_;
    std::optional<std::size_t> surveyedFor_;
    bool isSurveying_ = false;
    bool isQuiet_ = true;
    std::vector<MapEdit> edits_;
    std::vector<MapTile> asked_;
    std::size_t onScreen_ = 0;
    std::map<MapTile, Record> records_;
    std::set<std::string> drafts_;
    std::size_t running_ = 0;
    bool hasNews_ = false;
    MapClock::time_point told_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
