#include "world/world_map.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <exception>
#include <filesystem>
#include <format>
#include <functional>
#include <iostream>
#include <set>
#include <utility>

#include "utility/hash.hpp"
#include "world/map_water.hpp"
#include "world/open_sea.hpp"
#include "world/world_info.hpp"

namespace stageforge {
namespace {

constexpr float kFinestPixel = 0.04F;
constexpr unsigned kDeepest = 20;
constexpr unsigned kMostSteps = 3;
constexpr unsigned kWideGap = 3;
constexpr unsigned kMostBack = 2;
constexpr std::ptrdiff_t kLeastShared = 2;
constexpr std::uint64_t kPainting = 21;
constexpr std::size_t kShapeShare = 3;
constexpr std::size_t kPlantShare = 16;
constexpr std::size_t kMostRunning = 3;
constexpr std::chrono::milliseconds kTurn{100};
constexpr std::chrono::milliseconds kNewsGap{500};

bool isWithin(const MapTile& tile) {
    return tile.x >> tile.level == 0 && tile.y >> tile.level == 0;
}

std::string nameOf(const MapTile& tile) {
    return std::format("{}-{}-{}", tile.level, tile.x, tile.y);
}

stagekit::Image joined(const std::filesystem::path& folder,
                       const std::array<std::string, 4>& files) {
    stagekit::Image out(kTilePixels, kTilePixels, {0, 0, 0, 0});
    for (int quarter = 0; quarter < 4; ++quarter) {
        const std::string& file = files[static_cast<std::size_t>(quarter)];
        if (!file.empty()) {
            out.paste(reduced(stagekit::Image::read(folder / file), 2),
                      quarter % 2 * kTilePixels / 2, quarter / 2 * kTilePixels / 2);
        }
    }
    return out;
}

}  // namespace

void WorldMap::open(std::shared_ptr<const OpenPlace> place) {
    supplies_ = {
        std::move(place), std::make_shared<RegionExtents>(),
        std::make_shared<ModelPool>(memory_ / kShapeShare),
        std::make_shared<MapPictures>(memory_ - memory_ / kShapeShare - memory_ / kPlantShare),
        std::make_shared<MapPlants>(memory_ / kPlantShare)};
    errands_.later([this, open = supplies_.place](const stagekit::IWorlds&) -> Finish {
        const MapSquare square = squareOf(open->world->regions);
        const WorldInfo& world = *open->world;
        const std::string family =
            std::format("{:016x}", Hash().add(kPainting).add(world.regions.version()).value());
        Sets sets{.land = std::format("{}-{:016x}", family, landKey(world))};
        sets.water = std::format("{}-{:016x}", sets.land, waterKey(world));
        return [this, square, family, sets = std::move(sets)] {
            const std::string older = shelf_.olderSet(family, sets.water, nameOf({}));
            start(square, sets, {older.substr(0, sets.land.size()), older});
        };
    });
}

void WorldMap::start(const MapSquare& square, Sets sets, Sets older) {
    square_ = square;
    sets_ = std::move(sets);
    supplies_.lost = std::make_shared<LostAssets>(
        (shelf_.folder() / shelf_.keptFile(sets_.land, "lost")).replace_extension("txt"));
    older_ = std::move(older);
    shelf_.keepOnly({sets_.land, sets_.water, older_.land, older_.water});
    for (unsigned level = 0; level <= kBaseLevel; ++level) {
        for (unsigned y = 0; y < 1U << level; ++y) {
            for (unsigned x = 0; x < 1U << level; ++x) {
                records_[{level, x, y}];
            }
        }
    }
    refresh();
    dropOlder();
    paintSea();
}

void WorldMap::dropOlder() {
    const auto isOld = [&](const auto& entry) {
        const auto& [tile, record] = entry;
        return tile.level <= kBaseLevel && record.shown != record.file &&
               keptNames(older_, nameOf(tile)).has(record.shown);
    };
    if (!older_.water.empty() && std::ranges::none_of(records_, isOld)) {
        older_ = {};
        shelf_.keepOnly({sets_.land, sets_.water});
    }
}

void WorldMap::close() {
    square_.reset();
    supplies_ = {};
    casting_.reset();
    isCast_ = false;
    isStalled_ = false;
    problem_.clear();
    hasSea_ = false;
    stock_.close();
    surveyedFor_.reset();
    isSurveying_ = false;
    edits_.clear();
    asked_.clear();
    onScreen_ = 0;
    records_.clear();
    drafts_.clear();
    running_ = 0;
    hasNews_ = false;
    ++revision_;
}

unsigned WorldMap::lastLevel() const {
    if (!square_) {
        return kBaseLevel;
    }
    const auto levels = static_cast<unsigned>(
        std::fmax(std::ceil(std::log2(square_->size / (kFinestPixel * kTilePixels))),
                  static_cast<float>(kBaseLevel)));
    return std::min(levels, kDeepest);
}

const WorldMap::Record* WorldMap::find(const MapTile& tile) const {
    const auto found = records_.find(tile);
    return found != records_.end() ? &found->second : nullptr;
}

std::uint64_t WorldMap::keyOf(const MapTile& tile) const {
    if (tile.level >= kBaseLevel) {
        return editsOn(edits_, lensFor(*square_, tile)).key;
    }
    Hash hash;
    bool isEdited = false;
    for (unsigned quarter = 0; quarter < 4; ++quarter) {
        const std::uint64_t key = find(tile.down(quarter))->edits;
        hash.add(key);
        isEdited = isEdited || key != 0;
    }
    return isEdited ? hash.value() : 0;
}

WorldMap::Names WorldMap::keptNames(const Sets& sets, const std::string& name) const {
    return {shelf_.keptFile(sets.land, name), shelf_.keptFile(sets.water, name)};
}

WorldMap::Names WorldMap::namesOf(const MapTile& tile, std::uint64_t edits) const {
    if (edits == 0) {
        if (stock_.has(tile) || stock_.isEdge(tile)) {
            return keptNames(sets_, stock_.nameOf(tile));
        }
        if (tile.level <= kBaseLevel) {
            return keptNames(sets_, nameOf(tile));
        }
    }
    const auto nameIn = [&](const std::string& set) {
        return shelf_.fileOf(
            Hash().add(set).add(tile.level).add(tile.x).add(tile.y).add(edits).value());
    };
    return {nameIn(sets_.land), nameIn(sets_.water)};
}

const std::string& WorldMap::readyOf(const Names& names) const {
    return shelf_.state(names.land) == State::Ready ? names.land : names.water;
}

std::string WorldMap::fileOf(const MapTile& tile, std::uint64_t edits) const {
    const Names names = namesOf(tile, edits);
    const std::string& ready = readyOf(names);
    const std::string draft = draftOf(names);
    return shelf_.state(ready) != State::Ready && drafts_.contains(draft) ? draft : ready;
}

std::string WorldMap::draftOf(const Names& names) const {
    return shelf_.fileOf(Hash().add("draft").add(names.water).value());
}

void WorldMap::name(const MapTile& tile, Record& record) {
    record.edits = keyOf(tile);
    std::string file = fileOf(tile, record.edits);
    if (file == record.file) {
        return;
    }
    record.file = std::move(file);
    record.painting.reset();
    record.isRunning = false;
    record.state = shelf_.state(record.file);
    if (record.state == State::Ready) {
        record.shown = record.file;
    } else if (record.shown.empty() && !older_.water.empty() && tile.level <= kBaseLevel) {
        const std::string old = readyOf(keptNames(older_, nameOf(tile)));
        record.shown = shelf_.state(old) == State::Ready ? old : std::string();
    }
}

void WorldMap::refresh() {
    for (auto at = records_.rbegin(); at != records_.rend(); ++at) {
        name(at->first, at->second);
    }
    ++revision_;
}

void WorldMap::look(std::vector<MapTile> nearestFirst, std::size_t onScreen) {
    if (!square_) {
        return;
    }
    const auto isReal = [&](const MapTile& tile) {
        return tile.level <= lastLevel() && isWithin(tile);
    };
    const auto ring =
        nearestFirst.begin() + static_cast<std::ptrdiff_t>(std::min(onScreen, nearestFirst.size()));
    onScreen_ = static_cast<std::size_t>(std::count_if(nearestFirst.begin(), ring, isReal));
    std::erase_if(nearestFirst, std::not_fn(isReal));
    nearestFirst.resize(std::min(nearestFirst.size(), kMostTiles));
    onScreen_ = std::min(onScreen_, nearestFirst.size());
    asked_ = std::move(nearestFirst);
    std::set<MapTile> standIns;
    for (const MapTile& tile : asked_) {
        bool isReady = add(tile);
        for (MapTile wider = tile; !isReady && wider.level > kBaseLevel + 1;) {
            wider = wider.up();
            isReady = add(wider);
            standIns.insert(wider);
        }
    }
    forget(standIns);
    if (std::exchange(isStalled_, false)) {
        problem_.clear();
        cast();
    }
    ++revision_;
}

bool WorldMap::add(const MapTile& tile) {
    Record& record = records_[tile];
    if (record.state == State::Ready && shelf_.state(record.file) != State::Ready) {
        record = {.isForLater = record.isForLater};
    }
    if (record.file.empty()) {
        name(tile, record);
    }
    const bool isReady = record.state == State::Ready;
    if (isReady && tile.level > kBaseLevel) {
        shelf_.use(record.file);
    }
    return isReady;
}

void WorldMap::forget(const std::set<MapTile>& standIns) {
    const std::set<MapTile> wanted(asked_.begin(), asked_.end());
    const auto standsIn = [&](MapTile tile) {
        for (unsigned step = 0; step < kMostSteps && tile.level > 0; ++step) {
            tile = tile.up();
            if (wanted.contains(tile) && find(tile)->state != State::Ready) {
                return true;
            }
        }
        return false;
    };
    std::erase_if(records_, [&](const auto& entry) {
        const auto& [tile, record] = entry;
        return tile.level > kBaseLevel && !record.isRunning && !wanted.contains(tile) &&
               !(record.painting && isUseful(tile, record)) &&
               !(record.state == State::Ready && (standIns.contains(tile) || standsIn(tile)));
    });
}

void WorldMap::setEdits(std::vector<MapEdit> edits) {
    edits_ = std::move(edits);
    if (square_) {
        refresh();
    }
}

bool WorldMap::isOpen(const MapTile& tile) const {
    const Record* record = find(tile);
    return record != nullptr && record->state == State::None && !record->isRunning &&
           !isStuck(tile);
}

bool WorldMap::canJoin(const MapTile& tile) const {
    for (unsigned quarter = 0; quarter < 4; ++quarter) {
        const State state = find(tile.down(quarter))->state;
        if (state != State::Ready && state != State::Failed) {
            return false;
        }
    }
    return true;
}

std::optional<MapTile> WorldMap::nextBase() const {
    std::optional<MapTile> best;
    float nearest = 0;
    const auto across = [](const MapTile& tile, unsigned at) {
        return (static_cast<float>(at) + 0.5F) / static_cast<float>(1U << tile.level);
    };
    const MapTile focus = asked_.empty() ? MapTile{} : asked_.front();
    for (const auto& [tile, record] : records_) {
        if (tile.level != kBaseLevel || !isOpen(tile)) {
            continue;
        }
        const float gap = std::hypot(across(tile, tile.x) - across(focus, focus.x),
                                     across(tile, tile.y) - across(focus, focus.y));
        const float turn = record.painting ? gap - 2 : gap;
        if (!best || turn < nearest) {
            best = tile;
            nearest = turn;
        }
    }
    return best;
}

unsigned WorldMap::shownLevel(MapTile tile) const {
    while (tile.level > 0) {
        tile = tile.up();
        const Record* record = find(tile);
        if (record != nullptr && !record->shown.empty()) {
            return tile.level;
        }
    }
    return 0;
}

MapTile WorldMap::firstStepTo(const MapTile& tile) const {
    MapTile step = tile.up(kMostBack);
    while (step.level > kBaseLevel + 1 && lensFor(*square_, step).isClose()) {
        step = step.up();
    }
    return step;
}

bool WorldMap::isShared(const MapTile& step) const {
    const auto end = asked_.begin() + static_cast<std::ptrdiff_t>(onScreen_);
    return std::count_if(asked_.begin(), end, [&](const MapTile& tile) {
               return tile.level == step.level + 1 && tile.up() == step && isOpen(tile);
           }) >= kLeastShared;
}

MapTile WorldMap::stepTo(const MapTile& tile) const {
    const unsigned shown = std::max(shownLevel(tile), kBaseLevel);
    const auto isUntried = [&](const MapTile& step) {
        const Record* record = find(step);
        return step.level > shown &&
               (record == nullptr || (!record->isRunning && record->state == State::None));
    };
    if (tile.level > shown + kWideGap) {
        for (const MapTile& step : {firstStepTo(tile), tile.up(kMostBack)}) {
            if (isUntried(step)) {
                return step;
            }
        }
    }
    const MapTile step = tile.up();
    return isUntried(step) && isShared(step) ? step : tile;
}

std::optional<MapTile> WorldMap::nextOnScreen() const {
    std::optional<MapTile> best;
    for (std::size_t at = 0; at < onScreen_; ++at) {
        if (asked_[at].level <= kBaseLevel || !isOpen(asked_[at])) {
            continue;
        }
        const MapTile step = stepTo(asked_[at]);
        if (!best || step.level < best->level) {
            best = step;
        }
    }
    return best;
}

bool WorldMap::isUseful(const MapTile& tile, const Record& record) const {
    return record.isForLater || std::ranges::any_of(asked_, [&](const MapTile& asked) {
               return asked == tile ||
                      (asked.level > tile.level && asked.up(asked.level - tile.level) == tile &&
                       find(asked)->state == State::None);
           });
}

std::optional<MapTile> WorldMap::nextStarted() const {
    const auto found = std::ranges::find_if(records_, [&](const auto& entry) {
        return entry.second.isForLater && entry.second.painting && isOpen(entry.first);
    });
    return found != records_.end() ? std::optional(found->first) : std::nullopt;
}

std::optional<MapTile> WorldMap::nextStock() {
    while (const auto tile = stock_.takeNearest(asked_.empty() ? MapTile{} : asked_.front())) {
        if (keyOf(*tile) != 0) {
            continue;
        }
        const auto [found, isNew] = records_.try_emplace(*tile);
        if (isNew) {
            name(*tile, found->second);
        }
        found->second.isForLater = true;
        if (isOpen(*tile)) {
            return tile;
        }
    }
    return std::nullopt;
}

std::optional<MapTile> WorldMap::nextDeeper() {
    for (std::size_t at = 0; at < onScreen_; ++at) {
        const MapTile& tile = asked_[at];
        if (tile.level >= lastLevel() || tile.level < stock_.level()) {
            return std::nullopt;
        }
        for (unsigned quarter = 0; quarter < 4; ++quarter) {
            const MapTile part = tile.down(quarter);
            if (!records_.contains(part) &&
                shelf_.state(fileOf(part, keyOf(part))) == State::None) {
                Record& record = records_[part];
                name(part, record);
                record.isForLater = true;
                return part;
            }
        }
    }
    return std::nullopt;
}

std::optional<MapTile> WorldMap::next() {
    for (const auto& [tile, record] : records_) {
        if (tile.level < kBaseLevel && isOpen(tile) && canJoin(tile)) {
            return tile;
        }
    }
    if (!asked_.empty()) {
        MapTile wide = asked_.front();
        while (wide.level > kBaseLevel) {
            wide = wide.up();
        }
        if (wide.level == kBaseLevel && isOpen(wide)) {
            return wide;
        }
    }
    if (const auto step = nextOnScreen()) {
        if (const auto [found, isNew] = records_.try_emplace(*step); isNew) {
            name(*step, found->second);
        }
        return step;
    }
    if (const auto base = nextBase()) {
        return base;
    }
    if (const auto ring = nextFine(onScreen_, asked_.size())) {
        return ring;
    }
    if (!isQuiet_ || !surveyedFor_ || isViewWaiting()) {
        return std::nullopt;
    }
    if (const auto started = nextStarted()) {
        return started;
    }
    const auto deeper = nextDeeper();
    return deeper ? deeper : nextStock();
}

std::optional<MapTile> WorldMap::nextFine(std::size_t from, std::size_t to) const {
    for (std::size_t at = from; at < to; ++at) {
        if (asked_[at].level > kBaseLevel && isOpen(asked_[at])) {
            return asked_[at];
        }
    }
    return std::nullopt;
}

bool WorldMap::isAsked(const MapTile& tile) const {
    return std::ranges::find(asked_, tile) != asked_.end();
}

void WorldMap::update() {
    begin();
    tell();
}

void WorldMap::tell() {
    const auto now = MapClock::now();
    if (hasNews_ && (running_ == 0 || now - told_ >= kNewsGap)) {
        hasNews_ = false;
        told_ = now;
        ++revision_;
    }
}

bool WorldMap::isViewWaiting() const {
    return std::any_of(asked_.begin(), asked_.begin() + static_cast<std::ptrdiff_t>(onScreen_),
                       [&](const MapTile& tile) { return find(tile)->state == State::None; });
}

bool WorldMap::isSurveyDue() const {
    const bool needsSea = endlessWater(*supplies_.place->world) != nullptr;
    return surveyedFor_ != shelf_.limit() && !isSurveying_ && (hasSea_ || !needsSea) &&
           std::ranges::none_of(records_, [](const auto& entry) {
               return entry.first.level == kBaseLevel && entry.second.state != State::Ready;
           });
}

void WorldMap::survey() {
    isSurveying_ = true;
    ++running_;
    errands_.whenIdle(
        [this, wish = SurveyWish{
                   .square = *square_,
                   .land = (shelf_.folder() / shelf_.keptFile(sets_.land, "sea")).parent_path(),
                   .water = (shelf_.folder() / seaFile()).parent_path(),
                   .base = kBaseLevel,
                   .last = lastLevel(),
                   .hasSea = hasSea_,
                   .disk = shelf_.limit()}](const stagekit::IWorlds&) -> Finish {
            MapSurvey survey;
            try {
                survey = surveyOf(wish);
            } catch (const std::exception& error) {
                std::cerr << std::format("the map cannot be drawn ahead: {}\n", error.what());
                return [this, limit = wish.disk] {
                    --running_;
                    isSurveying_ = false;
                    surveyedFor_ = limit;
                };
            }
            return [this, limit = wish.disk, found = std::move(survey)]() mutable {
                --running_;
                dropStock(found.land.level());
                surveyedFor_ = limit;
                stock_.close();
                if (found.land.level() > kBaseLevel) {
                    stock_.open(std::move(found));
                }
                refresh();
            };
        });
}

void WorldMap::dropStock(unsigned level) {
    errands_.later([this, level, sets = sets_, folder = shelf_.folder(),
                    names = keptNames(sets_, "sea")](const stagekit::IWorlds&) -> Finish {
        const auto drop = [&](const std::string& file) {
            return dropOthers((folder / file).parent_path(), kBaseLevel, level);
        };
        return [this, sets, land = drop(names.land), water = drop(names.water)] {
            isSurveying_ = false;
            for (const std::string& name : land) {
                shelf_.forget(shelf_.keptFile(sets.land, name));
            }
            for (const std::string& name : water) {
                shelf_.forget(shelf_.keptFile(sets.water, name));
            }
        };
    });
}

bool WorldMap::isStray(const MapTile& tile, const std::string& file) const {
    return square_ && tile.level > kBaseLevel && !namesOf(tile, keyOf(tile)).has(file) &&
           (keptNames(sets_, MapStock::nameOf(tile, true)).has(file) ||
            keptNames(sets_, MapStock::nameOf(tile, false)).has(file));
}

void WorldMap::begin() {
    if (square_ && running_ < kMostRunning && isSurveyDue()) {
        survey();
    }
    while (square_ && running_ < kMostRunning) {
        if (const auto wider = isQuiet_ ? stock_.takeJoin() : std::nullopt) {
            joinStock(*wider);
            continue;
        }
        const auto tile = next();
        if (!tile) {
            return;
        }
        if (tile->level < kBaseLevel) {
            join(*tile);
        } else if (tile->level == kBaseLevel && !isCast_) {
            if (casting_) {
                return;
            }
            casting_ = std::make_shared<MapCasting>(*supplies_.place, [&] {
                MapLens lens = lensFor(*square_, *tile);
                lens.shown = columnOver(*square_);
                return lens;
            }());
            cast();
            return;
        } else {
            paint(*tile);
        }
    }
}

void WorldMap::cast() {
    ++running_;
    errands_.whenIdle([this, casting = casting_,
                       supplies = supplies_](const stagekit::IWorlds& worlds) -> Finish {
        bool isDone = false;
        try {
            isDone =
                casting->work(worlds, *supplies.place, *supplies.extents, MapClock::now() + kTurn);
        } catch (const std::exception& error) {
            return [this, problem = std::string(error.what())] { stall(problem); };
        }
        return [this, isDone] {
            --running_;
            isCast_ = isDone;
            if (!isDone) {
                cast();
            }
        };
    });
}

void WorldMap::stall(std::string problem) {
    --running_;
    isStalled_ = true;
    problem_ = std::move(problem);
    hasNews_ = true;
}

void WorldMap::join(const MapTile& tile) {
    Record& record = records_.at(tile);
    for (unsigned quarter = 0; quarter < 4; ++quarter) {
        if (records_.at(tile.down(quarter)).state == State::Failed) {
            record.state = State::Failed;
            hasNews_ = true;
            return;
        }
    }
    record.isRunning = true;
    ++running_;
    std::array<std::string, 4> parts;
    bool isLand = true;
    bool isWhole = true;
    for (unsigned quarter = 0; quarter < 4; ++quarter) {
        const MapTile at = tile.down(quarter);
        const Record& part = records_.at(at);
        parts[quarter] = part.file;
        const Names names = namesOf(at, part.edits);
        isLand = isLand && parts[quarter] == names.land;
        isWhole = isWhole && names.has(parts[quarter]);
    }
    const Names names = namesOf(tile, record.edits);
    errands_.whenIdle([this, tile, asked = record.file,
                       file = !isWhole ? draftOf(names)
                              : isLand ? names.land
                                       : names.water,
                       isDraft = !isWhole, folder = shelf_.folder(),
                       parts = std::move(parts)](const stagekit::IWorlds&) -> Finish {
        const State state = savePicture(folder / file, [&] { return joined(folder, parts); });
        return [this, tile, asked, file, state, isDraft] {
            finish(tile, asked, file, state, isDraft);
        };
    });
}

void WorldMap::joinStock(const MapTile& tile) {
    ++running_;
    std::array<std::string, 4> parts;
    bool isLand = true;
    for (unsigned quarter = 0; quarter < 4; ++quarter) {
        const MapTile part = tile.down(quarter);
        const Names names = keptNames(sets_, stock_.nameOf(part));
        if (stock_.has(part)) {
            parts[quarter] = readyOf(names);
        }
        isLand = isLand && parts[quarter] == names.land;
    }
    const Names names = keptNames(sets_, stock_.nameOf(tile));
    errands_.whenIdle([this, tile, file = isLand ? names.land : names.water,
                       folder = shelf_.folder(),
                       parts = std::move(parts)](const stagekit::IWorlds&) -> Finish {
        const State state = savePicture(folder / file, [&] { return joined(folder, parts); });
        return [this, tile, file, state] {
            --running_;
            shelf_.put(file, state);
            stocked(tile, file, state);
            if (!keptNames(sets_, stock_.nameOf(tile)).has(file)) {
                shelf_.drop(file);
            }
        };
    });
}

void WorldMap::stocked(const MapTile& tile, const std::string& file, State state) {
    if (state != State::Ready || !keptNames(sets_, stock_.nameOf(tile)).has(file)) {
        return;
    }
    stock_.add(tile);
    const auto found = records_.find(tile);
    if (found != records_.end() && found->second.file != file) {
        name(tile, found->second);
        hasNews_ = true;
    }
}

void WorldMap::paint(const MapTile& tile) {
    Record& record = records_.at(tile);
    if (!record.painting) {
        const MapLens lens = lensFor(*square_, tile);
        record.painting = std::make_shared<MapPainting>(
            supplies_, lens, tile.level == kBaseLevel ? casting_->cast() : nullptr,
            editsOn(edits_, lens));
    }
    record.isRunning = true;
    ++running_;
    errands_.whenIdle(
        [this, tile, painting = std::move(record.painting), asked = record.file,
         names = namesOf(tile, record.edits), draft = draftOf(namesOf(tile, record.edits)),
         lost = supplies_.lost,
         folder = shelf_.folder()](const stagekit::IWorlds& worlds) mutable -> Finish {
            std::string file = asked;
            State state = State::None;
            bool isDone = false;
            try {
                isDone = painting->work(worlds, MapClock::now() + kTurn);
            } catch (const std::exception& error) {
                return [this, tile, asked, problem = std::string(error.what())] {
                    problem_ = problem;
                    finish(tile, asked, asked, State::Failed, false);
                };
            }
            if (isDone) {
                state = savePicture([&] {
                    stagekit::Image picture = painting->finish();
                    file = painting->isPartial()    ? draft
                           : painting->showsWater() ? names.water
                                                    : names.land;
                    return NamedPicture{folder / file, std::move(picture)};
                });
                painting.reset();
                lost->save();
            }
            return [this, tile, asked, file, state, isDraft = file == draft,
                    painting = std::move(painting)] {
                finish(tile, asked, file, state, isDraft, painting);
            };
        });
}

void WorldMap::finish(const MapTile& tile, const std::string& asked, const std::string& made,
                      State state, bool isDraft, std::shared_ptr<MapPainting> unfinished) {
    --running_;
    if (isDraft && state == State::Ready) {
        drafts_.insert(made);
    }
    const std::string& file = state == State::Ready ? made : asked;
    const auto found = records_.find(tile);
    const bool isCurrent = found != records_.end() && found->second.file == asked;
    if (isCurrent) {
        found->second.file = file;
    }
    if (state != State::None) {
        shelf_.put(file, state);
        hasNews_ = true;
        if (isStray(tile, file)) {
            shelf_.drop(file);
        } else if (stock_.isEdge(tile)) {
            stocked(tile, file, state);
        }
    }
    if (!isCurrent) {
        return;
    }
    Record& record = found->second;
    if (tile.level > kBaseLevel && !isAsked(tile) &&
        (state == State::None ? !isUseful(tile, record) : record.isForLater)) {
        records_.erase(found);
        return;
    }
    record.isRunning = false;
    record.state = state;
    record.painting = std::move(unfinished);
    if (state == State::Ready) {
        record.shown = file;
        dropOlder();
    }
}

std::vector<WorldMap::Shown> WorldMap::tiles() const {
    std::map<MapTile, std::string> out;
    const auto show = [&](const MapTile& tile) {
        const Record* record = find(tile);
        if (record == nullptr || record->shown.empty()) {
            return false;
        }
        out.emplace(tile, record->shown);
        return true;
    };
    const auto isCovered = [&](MapTile part, unsigned level) {
        while (part.level > level + 1) {
            part = part.up();
            if (out.contains(part)) {
                return true;
            }
        }
        return false;
    };
    const auto showParts = [&](const MapTile& tile) {
        for (const auto& [part, record] : records_) {
            const unsigned finer = part.level - tile.level;
            if (part.level > tile.level && part.x >> finer == tile.x && part.y >> finer == tile.y &&
                !isCovered(part, tile.level)) {
                show(part);
            }
        }
    };
    for (const MapTile& tile : asked_) {
        const bool isReady = show(tile);
        bool hasWider = false;
        for (MapTile wider = tile; wider.level > 0 && !hasWider;) {
            wider = wider.up();
            hasWider = show(wider);
        }
        if (!isReady) {
            showParts(tile);
        }
    }
    std::vector<Shown> list;
    for (auto& [tile, file] : out) {
        list.push_back({tile, std::move(file)});
    }
    return list;
}

WorldMap::Progress WorldMap::progress() const {
    Progress out;
    out.later = stock_.left();
    for (const auto& [tile, record] : records_) {
        const bool isFailed = record.state == State::Failed ||
                              (record.state == State::None && !record.isRunning && isStuck(tile));
        const bool isDone = record.state == State::Ready || isFailed;
        if (tile.level == kBaseLevel) {
            ++out.all;
            out.done += isDone ? 1 : 0;
        }
        out.failed += isFailed ? 1 : 0;
    }
    for (std::size_t at = 0; at < onScreen_; ++at) {
        out.waiting += find(asked_[at])->state == State::None && !isStuck(asked_[at]) ? 1 : 0;
    }
    if (supplies_.models) {
        ModelPool::Count count = supplies_.models->count();
        MapPictures::Count pictures = supplies_.pictures->count();
        out.missing = count.missing + pictures.missing;
        out.problem = !problem_.empty()        ? problem_
                      : !count.problem.empty() ? std::move(count.problem)
                                               : std::move(pictures.problem);
    }
    return out;
}

std::optional<WorldMap::Sea> WorldMap::sea() const {
    return square_ && hasSea_ ? std::optional(Sea{seaSquare(*square_), seaFile()}) : std::nullopt;
}

std::string WorldMap::seaFile() const { return shelf_.keptFile(sets_.water, "sea"); }

void WorldMap::paintSea() {
    const std::string file = seaFile();
    if (endlessWater(*supplies_.place->world) == nullptr) {
        return;
    }
    if (shelf_.state(file) == State::Ready) {
        hasSea_ = true;
        return;
    }
    errands_.later([this, file, path = shelf_.folder() / file, world = supplies_.place->world,
                    square = seaSquare(*square_)](const stagekit::IWorlds&) -> Finish {
        const State state = savePicture(path, [&] { return seaPicture(*world, square); });
        return [this, file, state] {
            shelf_.put(file, state);
            hasSea_ = file == seaFile() && state == State::Ready;
        };
    });
}

std::size_t WorldMap::modelsLoaded() const {
    return supplies_.models ? supplies_.models->count().loaded : 0;
}

}  // namespace stageforge
