#include "world/map_painting.hpp"

#include <algorithm>
#include <future>
#include <tuple>
#include <utility>

#include "world/map_water.hpp"
#include "world/world_info.hpp"

namespace stageforge {
namespace {

constexpr std::size_t kReadAtOnce = 4;
constexpr float kFillingPixels = 8;
constexpr float kLonePixels = 4;
constexpr float kLeastRoom = 0.5F;
constexpr const char* kModel = "model ";
constexpr const char* kPicture = "picture ";
constexpr SketchSize kTile{kTilePixels, kTilePixels};

stagekit::Matrix viewOf(const MapLens& lens, const OpenPlace& place) {
    return viewFromAbove({place.inScene(lens.shown.low), place.inScene(lens.shown.high)}, kTile);
}

}  // namespace

MapPainting::MapPainting(MapSupplies supplies, const MapLens& lens,
                         std::shared_ptr<const MapCast> far, TileEdits edits)
    : supplies_(std::move(supplies)),
      lens_(lens),
      far_(std::move(far)),
      edits_(std::move(edits)),
      sketch_(kTile, viewOf(lens, *supplies_.place)) {
    const stagekit::Vec3& low = lens_.shown.low;
    const MapSquare square{low.x, low.z, lens_.shown.size().x};
    if (auto water = std::make_shared<const MapWater>(supplies_.place, square,
                                                      kTilePixels * Sketch::kSamples);
        !water->empty() || water->colorsModels()) {
        sketch_.flood(std::move(water));
    }
}

bool MapPainting::work(const stagekit::IWorlds& worlds, MapClock::time_point until) {
    if (rounds_.empty()) {
        rounds_ = roundsFor(supplies_.place->world->regions, lens_);
        if (far_) {
            rounds_.front().regions.clear();
        }
    }
    while (round_ < rounds_.size()) {
        if (region_ < rounds_[round_].regions.size()) {
            readNext(worlds);
        } else if (!isChosen_) {
            choose();
        } else if (!left_.empty()) {
            drawNext(worlds);
        } else {
            endRound();
        }
        if (MapClock::now() >= until) {
            break;
        }
    }
    return round_ >= rounds_.size();
}

void MapPainting::readNext(const stagekit::IWorlds& worlds) {
    const RegionId region = rounds_[round_].regions[region_++];
    const RegionIndex& regions = supplies_.place->world->regions;
    if (isNeeded(supplies_.extents->of(region))) {
        supplies_.extents->set(
            region, near_.add(worlds.read(regions.at(region).id), *supplies_.place, lens_));
    }
    if (!lens_.isClose()) {
        return;
    }
    if (isNeeded(supplies_.plants->extentOf(region))) {
        near_.add(
            supplies_.plants->read(worlds, region, *supplies_.place, *supplies_.models, lens_));
    }
    for (const std::string& model : supplies_.plants->unreadIn(region)) {
        isPartial_ = isPassing(kModel + model, false) || isPartial_;
    }
}

bool MapPainting::isPassing(const std::string& asset, bool isRead) const {
    if (isRead) {
        supplies_.lost->find(asset);
        return false;
    }
    return supplies_.lost->lose(asset) == LostAssets::Loss::New;
}

bool MapPainting::isNeeded(const std::optional<stagekit::Bounds>& extent) const {
    return !extent || (!extent->empty() && meetsOnMap(*extent, lens_.shown) && !isFull(*extent));
}

float MapPainting::roomIn(const stagekit::Bounds& box) const {
    return sketch_.roomIn(inScene(box));
}

bool MapPainting::isFull(const stagekit::Bounds& box) const {
    return lens_.isClose() ? sketch_.hides(inScene(box)) : roomIn(box) <= 0;
}

stagekit::Bounds MapPainting::inScene(const stagekit::Bounds& box) const {
    return {supplies_.place->inScene(box.low), supplies_.place->inScene(box.high)};
}

bool MapPainting::isShown(const MapThing& thing, float distance) const {
    if (thing.nearest > distance || edits_.gone.contains(thing.id)) {
        return false;
    }
    auto parent = near_.nearestOf(thing.parent);
    if (!parent && far_) {
        parent = far_->nearestOf(thing.parent);
    }
    return distance < parent.value_or(thing.farthest);
}

void MapPainting::choose() {
    chosen_.clear();
    left_.clear();
    const float distance = lens_.modelsFrom(rounds_[round_].distance);
    const bool isFilling = round_ > 0 && !lens_.isClose();
    const float pixels = !isFilling ? 0 : sketch_.empty() ? kLonePixels : kFillingPixels;
    const float least = pixels / lens_.pixelsPerMeter;
    const auto fits = [&](const stagekit::Bounds& box) {
        return !isFull(box) && (!isFilling || roomIn(box) >= kLeastRoom);
    };
    const auto take = [&](const std::vector<MapThing>& things) {
        for (const MapThing& thing : things) {
            if (thing.width() >= least && isShown(thing, distance) &&
                meetsOnMap(thing.box, lens_.shown) && fits(thing.box) &&
                (thing.id == 0 || !done_.contains(thing.id))) {
                chosen_.push_back(&thing);
            }
        }
    };
    take(near_.things());
    if (far_) {
        take(far_->things());
    }
    if (round_ == 0) {
        for (const MapThing& thing : edits_.added) {
            chosen_.push_back(&thing);
        }
    }
    std::ranges::stable_sort(chosen_, [](const MapThing* a, const MapThing* b) {
        return std::tie(a->model, a->id) < std::tie(b->model, b->id);
    });
    for (std::uint32_t at = 0; at < chosen_.size(); ++at) {
        if (at == 0 || chosen_[at]->model != chosen_[at - 1]->model) {
            left_.push_back({at, 0});
        }
        ++left_.back().count;
    }
    isChosen_ = true;
}

std::size_t MapPainting::quickest() const {
    std::size_t best = 0;
    auto soonest = ModelPool::State::Loading;
    for (std::size_t at = 0; at < left_.size() && soonest != ModelPool::State::Ready; ++at) {
        const auto state = supplies_.models->state({chosen_[left_[at].first]->model, lens_.steps});
        if (state < soonest) {
            best = at;
            soonest = state;
        }
    }
    return best;
}

MapPainting::Share MapPainting::takeQuickest() {
    const auto next = left_.begin() + static_cast<std::ptrdiff_t>(quickest());
    const Share share = *next;
    left_.erase(next);
    return share;
}

MapPainting::Drawable MapPainting::read(const stagekit::IWorlds& worlds, const Share& share) const {
    const std::span things = thingsOf(share);
    Drawable out{.share = share,
                 .model = supplies_.models->get(worlds, {things.front()->model, lens_.steps})};
    out.isPartial = isPassing(kModel + keyOf(things.front()->model), out.model != nullptr);
    if (out.model) {
        addPictures(worlds, things, out);
    }
    return out;
}

void MapPainting::drawNext(const stagekit::IWorlds& worlds) {
    std::vector<std::future<Drawable>> others;
    const Share first = takeQuickest();
    while (others.size() + 1 < kReadAtOnce && !left_.empty()) {
        others.push_back(std::async(std::launch::async, [this, &worlds, share = takeQuickest()] {
            return read(worlds, share);
        }));
    }
    std::vector<Drawable> drawables;
    drawables.push_back(read(worlds, first));
    for (std::future<Drawable>& other : others) {
        drawables.push_back(other.get());
    }
    std::ranges::for_each(drawables, [this](const Drawable& drawable) { draw(drawable); });
}

void MapPainting::draw(const Drawable& drawable) {
    const auto& [share, model, pictures, isPartial] = drawable;
    isPartial_ = isPartial_ || isPartial;
    const std::span things = thingsOf(share);
    for (std::uint32_t at = 0; at < share.count; ++at) {
        done_.insert(things[at]->id);
        if (model) {
            sketch_.draw(*model, pictures, things[at]->place, things[at]->look, share.first + at);
        }
    }
}

void MapPainting::addPictures(const stagekit::IWorlds& worlds,
                              std::span<const MapThing* const> things, Drawable& out) const {
    const SketchModel& model = *out.model;
    out.pictures = model.levels();
    const std::span<const KeyedPicture> keyed = model.keyed();
    if (keyed.empty()) {
        return;
    }
    std::vector<PictureDemand> demands(keyed.size());
    for (const MapThing* thing : things) {
        sketch_.measure(model, thing->place, demands);
    }
    for (std::size_t at = 0; at < keyed.size(); ++at) {
        const auto& [image, key, cut, isWhole] = keyed[at];
        const float side = demands[at].side();
        if (side <= 0) {
            continue;
        }
        auto levels = supplies_.pictures->get(worlds, {key, cut, side, isWhole});
        out.isPartial = isPassing(kPicture + key, levels != nullptr) || out.isPartial;
        if (levels) {
            out.pictures.put(*image, cut, std::move(levels));
        }
    }
}

void MapPainting::endRound() {
    if (lens_.isClose()) {
        sketch_.cover();
    } else {
        sketch_.keep();
    }
    isChosen_ = false;
    chosen_.clear();
    region_ = 0;
    near_.drop([&](const MapThing& thing) {
        return (thing.id != 0 && done_.contains(thing.id)) || isFull(thing.box);
    });
    ++round_;
    if (isFull(lens_.shown)) {
        round_ = rounds_.size();
    }
}

MapCasting::MapCasting(const OpenPlace& place, const MapLens& lens)
    : lens_(lens), regions_(roundsFor(place.world->regions, lens).front().regions) {}

bool MapCasting::work(const stagekit::IWorlds& worlds, const OpenPlace& place,
                      RegionExtents& extents, MapClock::time_point until) {
    while (next_ < regions_.size() && MapClock::now() < until) {
        const RegionId region = regions_[next_];
        extents.set(region,
                    cast_->add(worlds.read(place.world->regions.at(region).id), place, lens_));
        ++next_;
    }
    return next_ >= regions_.size();
}

}  // namespace stageforge
