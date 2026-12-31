#include "world/world_stream.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <ranges>
#include <utility>

#include "world/world_info.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kAimStep = 5;
constexpr float kAhead = 40;
constexpr float kKeepAhead = 120;
constexpr float kFirst = -1;
constexpr float kBehind = 4;
constexpr float kTurn = 0.9F;
constexpr float kSoonFinest = 0.5F;
constexpr float kHeadShare = 0.5F;
constexpr std::size_t kBlockBytes = 4096;
constexpr std::size_t kObjectBytes = 700;
constexpr std::size_t kWorthGrowing = 16;
constexpr std::chrono::seconds kLivePause{1};
constexpr std::chrono::seconds kLiveRankPause{10};

}  // namespace

void WorldStream::open(std::shared_ptr<const OpenPlace> place, const Scene& scene,
                       const TakenObjects& taken) {
    close();
    place_ = std::move(place);
    scene_ = &scene;
    taken_ = &taken;
}

void WorldStream::close() {
    place_.reset();
    conditions_.clear();
    models_ = {};
    plants_.clear();
    standIns_.clear();
    live_.clear();
    livePlaces_.clear();
    heads_.clear();
    orphans_.clear();
    cut_.clear();
    loaded_.clear();
    active_.clear();
    wanted_.clear();
    targeted_.clear();
    marked_.clear();
    lost_.clear();
    fresh_.clear();
    chosenAt_.reset();
    target_.reset();
    takenSeen_.reset();
    modelsSeen_.reset();
    bytes_ = 0;
    full_ = false;
    ++revision_;
}

void WorldStream::turnCondition(const std::string& condition, bool on) {
    if (on ? conditions_.insert(condition).second : conditions_.erase(condition) > 0) {
        chosenAt_.reset();
        ++revision_;
    }
}

void WorldStream::setDetail(const WorldDetail& detail) {
    detail_ = detail;
    ++changes_;
    models_.setFirstStep(detail.firstStep);
    chosenAt_.reset();
}

void WorldStream::look(const Vec3& eye, float sight, const Vec3& ahead, float finest) {
    if (sight != sight_) {
        chosenAt_.reset();
    }
    if (eye != eye_ || sight != sight_ || finest != finest_) {
        ++changes_;
    }
    eye_ = eye;
    sight_ = sight;
    ahead_ = ahead;
    finest_ = finest;
    standIns_.look(eye, sight, finest);
}

void WorldStream::prepare(std::optional<Vec3> eye) {
    target_ = eye;
    chosenAt_.reset();
}

RegionReach WorldStream::reachAt(const Vec3& eye, float ahead) const {
    return {place_->inGame(eye), sight_, ahead};
}

void WorldStream::update() {
    const auto now = std::chrono::steady_clock::now();
    if (!isOpen() || now - updated_ < pause_) {
        return;
    }
    updated_ = now;
    const bool moved =
        !chosenAt_ || stagekit::length(*chosenAt_ - eye_) >= kAimStep * kUnitsPerMeter;
    if (moved) {
        choose();
    }
    if (moved || stale_) {
        arrange();
        choosePlants();
    }
    if (takenSeen_ != taken_->revision()) {
        markTaken();
    }
    const bool isNew = moved || turned();
    if (isNew) {
        roomGrowth_ = RoomGrowth::Open;
    }
    const bool hasLiveNeeds = needsLive();
    const bool isLiveOld = !live_.empty() && now - liveRanked_ >= kLiveRankPause;
    const bool isUnranked =
        isNew || hasLeft_ || isLiveOld || sceneSeen_ != scene_->objects().size();
    if (isUnranked) {
        rankModels();
    } else if (stale_) {
        rankFresh();
    }
    if (hasLiveNeeds || isUnranked) {
        needLive();
    }
    if (isUnranked || stale_ || hasLiveNeeds || modelsSeen_ != models_.revision()) {
        wishModels();
    } else if (models_.wantsPictures()) {
        source_.loadPictures(models_.planPictures(limits_.models));
        if (roomGrowth_ != RoomGrowth::Over && models_.isFull() &&
            models_.shapeRoom(limits_.models) > shapeRoom_ + shapeRoom_ / kWorthGrowing) {
            roomGrowth_ = RoomGrowth::Begun;
            wishModels();
        }
    }
    stale_ = false;
}

void WorldStream::choose() {
    chosenAt_ = eye_;
    ++now_;
    cut_.clear();
    const RegionIndex& index = info().regions;
    wanted_ = index.around(reachAt(eye_, kAhead), conditions_);
    targeted_ = target_ ? index.around(reachAt(*target_, 0), conditions_) : std::vector<RegionId>();
    if (!targeted_.empty()) {
        const std::set<RegionId> first(targeted_.begin(), targeted_.end());
        std::erase_if(wanted_, [&](RegionId region) { return first.contains(region); });
        wanted_.insert(wanted_.begin(), targeted_.begin(), targeted_.end());
        std::ranges::stable_sort(wanted_, {}, [&](RegionId region) { return index.depth(region); });
    }
}

std::size_t WorldStream::costOf(RegionId region) const {
    const Region* found = find(region);
    return found != nullptr ? found->block->bytes
                            : kBlockBytes + info().regions.at(region).objects * kObjectBytes;
}

void WorldStream::keepToLimit() {
    std::size_t used = 0;
    const auto cut = std::ranges::find_if(wanted_, [&](RegionId region) {
        used += costOf(region);
        return used > limits_.regions;
    });
    full_ = cut != wanted_.end();
    cut_.insert(cut_.end(), cut, wanted_.end());
    wanted_.erase(cut, wanted_.end());
}

void WorldStream::letGo() {
    const RegionIndex& index = info().regions;
    std::ranges::sort(active_, std::ranges::greater(),
                      [&](RegionId region) { return index.depth(region); });
    for (const RegionId region : std::vector<RegionId>(active_)) {
        const Region& at = loaded_.at(region);
        const std::string& condition = index.at(region).condition;
        const bool isOff = !condition.empty() && !conditions_.contains(condition);
        if (at.below == 0 && at.used != now_ &&
            (full_ || isOff || !index.sees(region, reachAt(eye_, kKeepAhead)))) {
            deactivate(region);
        }
    }
}

void WorldStream::arrange() {
    const RegionIndex& index = info().regions;
    keepToLimit();
    for (const RegionId region : wanted_) {
        if (const auto found = loaded_.find(region); found != loaded_.end()) {
            found->second.used = now_;
        }
    }
    letGo();
    std::vector<RegionId> unread;
    for (const RegionId region : wanted_) {
        const auto found = loaded_.find(region);
        const auto parent = index.parent(region);
        const auto above = parent ? loaded_.find(*parent) : loaded_.end();
        if (found == loaded_.end()) {
            unread.push_back(region);
        } else if (!found->second.active &&
                   (!parent || (above != loaded_.end() && above->second.active))) {
            activate(region);
        }
    }
    markWaiting();
    source_.readRegions(std::move(unread));
    dropRegions();
}

void WorldStream::dropRegions() {
    std::erase_if(loaded_, [&](const auto& entry) {
        const Region& at = entry.second;
        return !at.block->isRead && !at.active && at.used != now_;
    });
    if (bytes_ <= limits_.regions) {
        return;
    }
    std::vector<std::pair<std::uint64_t, RegionId>> unused;
    for (const auto& [region, at] : loaded_) {
        if (!at.active && at.used != now_) {
            unused.emplace_back(at.used, region);
        }
    }
    std::ranges::sort(unused);
    for (const auto& [used, region] : unused) {
        if (bytes_ <= limits_.regions) {
            break;
        }
        bytes_ -= loaded_.at(region).block->bytes;
        loaded_.erase(region);
    }
}

std::optional<StockRef> WorldStream::headOf(RegionId region, const std::string& id) const {
    for (std::optional<RegionId> at = region; at; at = info().regions.parent(*at)) {
        const Region* found = find(*at);
        if (found == nullptr) {
            break;
        }
        if (const auto object = found->block->ids.find(id); object != found->block->ids.end()) {
            return StockRef{*at, object->second};
        }
    }
    const auto elsewhere = heads_.find(id);
    return elsewhere != heads_.end() ? std::optional(elsewhere->second) : std::nullopt;
}

void WorldStream::join(const StockRef& child, const StockRef& head) {
    Region& region = loaded_.at(child.region);
    Region& above = loaded_.at(head.region);
    FamilyId& family = above.head[head.index];
    const RegionBlock::Spot& stand = above.block->spots[head.index];
    if (family == kNoFamily) {
        family = standIns_.add(head, stand.position, stand.nearest, above.child[head.index]);
    }
    region.child[child.index] = family;
    fresh_.insert(child.region);
    fresh_.insert(head.region);
    const RegionBlock::Spot& spot = region.block->spots[child.index];
    standIns_.join(
        family, {child.region, region.models[spot.model], spot.farthest, spot.middle, spot.radius});
    region.farthest = std::fmax(region.farthest, stand.nearest);
    region.slack = std::fmax(region.slack, stagekit::length(spot.middle - stand.position));
    if (region.head[child.index] != kNoFamily) {
        standIns_.nest(region.head[child.index], family);
    }
}

void WorldStream::linkHeads(RegionId id, Region& region) {
    const RegionBlock& block = *region.block;
    region.child.assign(block.objects.size(), kNoFamily);
    region.head.assign(block.objects.size(), kNoFamily);
    for (std::uint32_t index = 0; index < block.objects.size(); ++index) {
        const std::string& parent = block.objects[index].parent;
        if (parent.empty() || parent == block.objects[index].id) {
            continue;
        }
        if (const auto head = headOf(id, parent)) {
            join({id, index}, *head);
        } else {
            orphans_.emplace(parent, StockRef{id, index});
        }
    }
}

void WorldStream::linkOrphans(RegionId id) {
    const RegionBlock& block = *loaded_.at(id).block;
    for (std::uint32_t index = 0; index < block.objects.size(); ++index) {
        const std::string& name = block.objects[index].id;
        if (block.spots[index].nearest <= 0 || !heads_.emplace(name, StockRef{id, index}).second) {
            continue;
        }
        const auto [first, last] = orphans_.equal_range(name);
        for (auto orphan = first; orphan != last; ++orphan) {
            join(orphan->second, {id, index});
        }
        orphans_.erase(first, last);
    }
}

void WorldStream::activate(RegionId id) {
    Region& region = loaded_.at(id);
    region.active = true;
    region.farthest = region.block->farthest;
    region.slack = 0;
    region.taken.assign(region.block->objects.size(), false);
    if (region.models.empty()) {
        const RegionBlock& block = *region.block;
        for (std::size_t at = 0; at < block.models.size(); ++at) {
            region.models.push_back(models_.know(block.models[at], block.variations[at]));
        }
    }
    if (const auto parent = info().regions.parent(id)) {
        ++loaded_.at(*parent).below;
    }
    linkHeads(id, region);
    linkOrphans(id);
    active_.push_back(id);
    fresh_.insert(id);
    takenSeen_.reset();
    ++revision_;
}

void WorldStream::leaveHeads(RegionId id) {
    const Region& region = loaded_.at(id);
    std::set<FamilyId> families(region.child.begin(), region.child.end());
    families.erase(kNoFamily);
    for (const FamilyId family : families) {
        if (standIns_.leave(family, id)) {
            const StockRef head = standIns_.head(family);
            loaded_.at(head.region).head[head.index] = kNoFamily;
        }
    }
    for (std::uint32_t index = 0; index < region.child.size(); ++index) {
        if (region.child[index] != kNoFamily) {
            continue;
        }
        const auto [first, last] = orphans_.equal_range(region.block->objects[index].parent);
        const auto found = std::find_if(
            first, last, [&](const auto& orphan) { return orphan.second == StockRef{id, index}; });
        if (found != last) {
            orphans_.erase(found);
        }
    }
}

void WorldStream::releaseChildren(RegionId id) {
    Region& region = loaded_.at(id);
    std::set<FamilyId> families(region.head.begin(), region.head.end());
    families.erase(kNoFamily);
    std::set<RegionId> below;
    for (const FamilyId family : families) {
        below.merge(standIns_.regions(family));
    }
    for (const RegionId other : below) {
        Region& from = loaded_.at(other);
        for (std::uint32_t index = 0; index < from.child.size(); ++index) {
            if (families.contains(from.child[index])) {
                from.child[index] = kNoFamily;
                if (from.head[index] != kNoFamily) {
                    standIns_.nest(from.head[index], kNoFamily);
                }
                orphans_.emplace(from.block->objects[index].parent, StockRef{other, index});
            }
        }
    }
    std::ranges::for_each(families, [&](FamilyId family) { standIns_.dissolve(family); });
    for (std::uint32_t index = 0; index < region.head.size(); ++index) {
        region.head[index] = kNoFamily;
        const auto found = heads_.find(region.block->objects[index].id);
        if (found != heads_.end() && found->second == StockRef{id, index}) {
            heads_.erase(found);
        }
    }
}

void WorldStream::deactivate(RegionId id) {
    leaveHeads(id);
    releaseChildren(id);
    if (const auto parent = info().regions.parent(id)) {
        --loaded_.at(*parent).below;
    }
    loaded_.at(id).active = false;
    std::erase(active_, id);
    hasLeft_ = true;
    ++revision_;
}

void WorldStream::markWaiting() {
    const RegionIndex& index = info().regions;
    std::vector<RegionId> late = cut_;
    std::ranges::copy_if(wanted_, std::back_inserter(late), [&](RegionId region) {
        const Region* found = find(region);
        return found == nullptr || !found->active || !found->block->isRead;
    });
    for (const RegionId id : active_) {
        const bool waits = std::ranges::any_of(late, [&](RegionId region) {
            return index.parent(region) == id || index.touch(id, region);
        });
        changes_ += std::exchange(loaded_.at(id).waits, waits) != waits ? 1 : 0;
    }
}

void WorldStream::receive(const std::shared_ptr<const RegionBlock>& block) {
    if (!isOpen() || loaded_.contains(block->region)) {
        return;
    }
    bytes_ += block->bytes;
    loaded_[block->region] = {.block = block, .used = now_};
    stale_ = true;
}

void WorldStream::receive(const ActorData& model) {
    if (isOpen()) {
        models_.receive(model);
    }
}

void WorldStream::receive(const PlantBlock& plants) {
    if (isOpen()) {
        plants_.receive(plants, models_);
        ++changes_;
        stale_ = true;
    }
}

void WorldStream::choosePlants() {
    std::vector<PlantSpot> near;
    for (const RegionId id : active_) {
        const RegionBlock& block = *loaded_.at(id).block;
        const float distance =
            block.objects.empty()
                ? distanceTo(info().regions.at(id).seenFrom, place_->inGame(eye_)) * kUnitsPerMeter
                : distanceTo(block.bounds, eye_);
        near.push_back({id, distance});
    }
    plants_.choose(std::move(near), limits_.plants);
    ++changes_;
}

void WorldStream::miss(const std::string& model) {
    if (isOpen()) {
        models_.miss(model);
    }
}

bool WorldStream::isGone(std::string_view region, std::string_view id) const {
    const auto at = info().regions.find(region);
    if (!at) {
        return true;
    }
    const Region* loaded = find(*at);
    return loaded != nullptr && loaded->block->isRead ? !loaded->block->ids.contains(id)
                                                      : lost_.contains(id);
}

void WorldStream::markTaken() {
    for (const auto& [region, index] : marked_) {
        if (const auto found = loaded_.find(region);
            found != loaded_.end() && index < found->second.taken.size()) {
            found->second.taken[index] = false;
        }
    }
    marked_.clear();
    markLive();
    std::set<std::string, std::less<>> lost;
    for (const auto& [id, taken] : taken_->objects()) {
        if (isGone(taken.region, id)) {
            lost.insert(id);
        }
        if (const auto ref = find(taken.region, id)) {
            loaded_.at(ref->region).taken[ref->index] = true;
            marked_.push_back(*ref);
        }
    }
    lost_ = std::move(lost);
    takenSeen_ = taken_->revision();
    ++revision_;
}

void WorldStream::setLive(const std::vector<LiveThing>& things) {
    if (!isOpen() || (things.empty() && live_.empty())) {
        return;
    }
    const LiveThings::Changes changes = live_.set(things, models_);
    hasNewLive_ = hasNewLive_ || changes.hasNewModels;
    if (changes.hidesOthers) {
        markTaken();
    }
}

std::optional<StockRef> WorldStream::findLive(const std::string& id) const {
    for (const RegionId region : active_) {
        const RegionBlock& block = *loaded_.at(region).block;
        if (const auto found = block.ids.find(id); found != block.ids.end()) {
            return StockRef{region, found->second};
        }
    }
    return std::nullopt;
}

void WorldStream::markLive() {
    std::unordered_map<std::string, StockRef> places;
    for (const std::string& id : std::views::keys(live_.objects())) {
        const auto known = livePlaces_.find(id);
        const Region* region = known != livePlaces_.end() ? find(known->second.region) : nullptr;
        const auto place =
            region != nullptr && region->active ? std::optional(known->second) : findLive(id);
        if (place) {
            places.emplace(id, *place);
            loaded_.at(place->region).taken[place->index] = true;
            marked_.push_back(*place);
        }
    }
    livePlaces_ = std::move(places);
}

bool WorldStream::needsLive() const {
    return !live_.empty() && (hasNewLive_ || modelsSeen_ != models_.revision() ||
                              updated_ - liveNeeded_ >= kLivePause);
}

void WorldStream::needLive() {
    live_.need(models_, eye_);
    hasNewLive_ = false;
    liveNeeded_ = updated_;
}

bool WorldStream::turned() const {
    return stagekit::dot(ahead_, ahead_) > 0 && stagekit::dot(ahead_, rankedAhead_) < kTurn;
}

float WorldStream::rankOf(const RegionBlock::Spot& spot, const Vec3& eye) const {
    const float away = sizesAway(spot.middle, spot.radius, eye);
    const bool isBehind = stagekit::dot(spot.middle - eye, ahead_) < -spot.radius;
    return isBehind ? away * kBehind : away;
}

float WorldStream::rankIn(const Region& region, std::uint32_t index, const Vec3& eye) const {
    float out = rankOf(region.block->spots[index], eye);
    if (const FamilyId family = region.child[index]; family != kNoFamily) {
        const StockRef& head = standIns_.head(family);
        out = std::fmin(out, rankOf(loaded_.at(head.region).block->spots[head.index], eye));
    }
    return region.head[index] != kNoFamily ? out * kHeadShare : out;
}

void WorldStream::needAt(const Vec3& eye, std::span<const RegionId> regions, bool onlyFar) {
    const RegionIndex& index = info().regions;
    const float ahead = kAhead * kUnitsPerMeter;
    for (const RegionId id : regions) {
        const Region& region = loaded_.at(id);
        const RegionBlock& block = *region.block;
        const bool isFar = index.depth(id) == 0;
        if ((onlyFar && !isFar) ||
            distanceTo(block.bounds, eye) > region.farthest * sight_ + region.slack + ahead) {
            continue;
        }
        for (std::uint32_t at = 0; at < block.spots.size(); ++at) {
            const RegionBlock::Spot& spot = block.spots[at];
            const Reach reach = reachOf(region, at, eye);
            const float away = sizesAway(spot.middle, spot.radius, eye);
            if (reach.distance <= reach.farthest + ahead && away * finest_ * kSoonFinest <= 1) {
                models_.need(region.models[spot.model], rankIn(region, at, eye), away,
                             isFar && spot.nearest > 0);
            }
        }
    }
}

void WorldStream::rankRegions(std::span<const RegionId> regions) {
    if (target_) {
        needAt(*target_, regions, true);
    }
    needAt(eye_, regions, false);
    plants_.need(models_, eye_, sight_);
    fresh_.clear();
}

void WorldStream::rankFresh() { rankRegions(std::vector<RegionId>(fresh_.begin(), fresh_.end())); }

void WorldStream::rankModels() {
    models_.beginNeeds();
    rankedAhead_ = ahead_;
    hasLeft_ = false;
    liveRanked_ = updated_;
    rankRegions(active_);
    for (const Object& object : std::views::values(scene_->objects())) {
        if (object.isProp()) {
            models_.need(models_.know(modelOf(object)), kFirst);
        }
    }
    sceneSeen_ = scene_->objects().size();
}

void WorldStream::wishModels() {
    models_.needPictures(finest_, detail_.mostPixels);
    shapeRoom_ = models_.shapeRoom(limits_.models);
    const std::vector<std::string> dropped = models_.evict(shapeRoom_);
    if (!dropped.empty() && roomGrowth_ == RoomGrowth::Begun) {
        roomGrowth_ = RoomGrowth::Over;
    }
    for (const std::string& model : dropped) {
        source_.dropModel(model);
    }
    source_.loadModels(models_.takeWishes(shapeRoom_, models_.sharesRoom(limits_.models)));
    source_.loadPictures(models_.planPictures(limits_.models));
    modelsSeen_ = models_.revision();
}

bool WorldStream::isPrepared() {
    if (!target_) {
        return true;
    }
    const RegionIndex& index = info().regions;
    return !stale_ && chosenAt_ && std::ranges::all_of(targeted_, [&](RegionId id) {
        if (index.depth(id) > 0) {
            return true;
        }
        const Region* region = find(id);
        if (region == nullptr || !region->active) {
            return full_;
        }
        const std::vector<RegionBlock::Spot>& spots = region->block->spots;
        for (std::uint32_t at = 0; at < spots.size(); ++at) {
            const Reach reach = reachOf(*region, at, *target_);
            if (reach.distance <= reach.farthest &&
                models_.at(region->models[spots[at].model]).isComing()) {
                return false;
            }
        }
        return true;
    });
}

WorldStream::Progress WorldStream::progress() const {
    Progress out{.wanted = wanted_.size(),
                 .models = models_.ready(),
                 .regionBytes = bytes_,
                 .modelBytes = models_.bytes(),
                 .plantBytes = plants_.bytes(),
                 .plantsLeft = plants_.waiting(),
                 .full = full_ || models_.isFull() || plants_.isFull(),
                 .squeezed = models_.pictures().isSqueezed()};
    for (const RegionId region : wanted_) {
        if (const Region* found = find(region); found != nullptr && found->active) {
            ++(found->block->isRead ? out.regions : out.unread);
        }
    }
    out.wanted -= out.unread;
    return out;
}

const WorldStream::Region* WorldStream::find(RegionId region) const {
    const auto found = loaded_.find(region);
    return found != loaded_.end() ? &found->second : nullptr;
}

std::optional<StockRef> WorldStream::find(std::string_view region, std::string_view id) const {
    const auto at = isOpen() ? info().regions.find(region) : std::nullopt;
    const Region* found = at ? find(*at) : nullptr;
    if (found == nullptr || !found->active) {
        return std::nullopt;
    }
    const auto object = found->block->ids.find(id);
    return object != found->block->ids.end() ? std::optional(StockRef{*at, object->second})
                                             : std::nullopt;
}

const stagekit::PlacedObject* WorldStream::object(const StockRef& ref) const {
    const Region* region = find(ref.region);
    return region != nullptr && ref.index < region->block->objects.size()
               ? &region->block->objects[ref.index]
               : nullptr;
}

bool WorldStream::mayShow(const Region& region) const {
    return distanceTo(region.block->bounds, eye_) <= region.farthest * sight_ + region.slack;
}

WorldStream::Reach WorldStream::reachOf(const Region& region, std::uint32_t index,
                                        const Vec3& eye) const {
    const RegionBlock::Spot& spot = region.block->spots[index];
    const FamilyId family = region.child[index];
    if (family == kNoFamily) {
        return {stagekit::length(spot.position - eye), spot.farthest * sight_};
    }
    return {stagekit::length(standIns_.middle(family) - eye),
            standIns_.farthest(family, spot.farthest) * sight_};
}

bool WorldStream::isShown(const Region& region, std::uint32_t index) {
    const RegionBlock::Spot& spot = region.block->spots[index];
    const FamilyId outer = region.child[index];
    if (outer != kNoFamily && !standIns_.opens(outer, models_)) {
        return false;
    }
    if (const Reach reach = reachOf(region, index, eye_);
        reach.distance > reach.farthest ||
        sizesAway(spot.middle, spot.radius, eye_) * finest_ > 1) {
        return false;
    }
    if (const FamilyId family = region.head[index]; family != kNoFamily) {
        return !standIns_.opens(family, models_);
    }
    return stagekit::length(spot.position - eye_) >= spot.nearest * sight_ || region.waits;
}

bool WorldStream::isRemoved(const Region& region, std::uint32_t index) const {
    if (!region.taken[index]) {
        return false;
    }
    const auto id = taken_->find(region.block->objects[index].id);
    return id && scene_->find(*id) == nullptr;
}

bool WorldStream::isInReach(const Object& prop, float distance) {
    if (const auto ref = find(prop.prop->region, prop.prop->id)) {
        const Region& region = loaded_.at(ref->region);
        const FamilyId child = region.child[ref->index];
        const FamilyId head = region.head[ref->index];
        if ((child != kNoFamily && !standIns_.opens(child, models_)) ||
            (head != kNoFamily && standIns_.opens(head, models_))) {
            return false;
        }
        if (child != kNoFamily && standIns_.isGiven(child)) {
            return true;
        }
    }
    return distance <= prop.prop->farthest;
}

std::vector<StockRef> WorldStream::piecesUnder(const StockRef& head) const {
    std::vector<StockRef> out;
    const Region* region = find(head.region);
    const FamilyId family =
        region != nullptr && region->active ? region->head[head.index] : kNoFamily;
    if (family == kNoFamily) {
        return out;
    }
    for (const RegionId child : standIns_.regions(family)) {
        const Region& below = loaded_.at(child);
        for (std::uint32_t index = 0; index < below.child.size(); ++index) {
            if (below.child[index] == family) {
                out.push_back({child, index});
            }
        }
    }
    return out;
}

}  // namespace stageforge
