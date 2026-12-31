#pragma once

#include <chrono>
#include <cstddef>
#include <memory>
#include <optional>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "scene/level.hpp"
#include "scene/place.hpp"
#include "scene/taken_objects.hpp"
#include "world/live_things.hpp"
#include "world/model_table.hpp"
#include "world/plant_stream.hpp"
#include "world/region_block.hpp"
#include "world/region_index.hpp"
#include "world/stand_ins.hpp"
#include "world/world_limits.hpp"
#include "world/world_source.hpp"

namespace stageforge {

inline constexpr float kWorldSight = 1;

struct WorldDetail {
    float nearer = 1;
    int mostPixels = kMostPixels;
    std::size_t firstStep = 0;
};

class WorldStream {
public:
    struct Region {
        std::shared_ptr<const RegionBlock> block;
        std::vector<ModelId> models;
        std::vector<FamilyId> child;
        std::vector<FamilyId> head;
        std::vector<bool> taken;
        float farthest = 0;
        float slack = 0;
        unsigned below = 0;
        std::uint64_t used = 0;
        bool active = false;
        bool waits = false;
    };
    struct Progress {
        std::size_t regions = 0;
        std::size_t wanted = 0;
        std::size_t unread = 0;
        std::size_t models = 0;
        std::size_t regionBytes = 0;
        std::size_t modelBytes = 0;
        std::size_t plantBytes = 0;
        std::size_t plantsLeft = 0;
        bool full = false;
        bool squeezed = false;
    };

    struct Version {
        unsigned world = 0;
        unsigned models = 0;
        unsigned changes = 0;
        bool operator==(const Version&) const = default;
    };

    explicit WorldStream(IWorldSource& source) : source_(source), plants_(source) {}

    void setPause(std::chrono::milliseconds pause) { pause_ = pause; }
    void setLimits(const WorldLimits& limits) { limits_ = limits; }
    void setDetail(const WorldDetail& detail);
    void open(std::shared_ptr<const OpenPlace> place, const Scene& scene,
              const TakenObjects& taken);
    void close();
    void turnCondition(const std::string& condition, bool on);
    void look(const stagekit::Vec3& eye, float sight, const stagekit::Vec3& ahead = {},
              float finest = 0);
    void prepare(std::optional<stagekit::Vec3> eye);
    void setLive(const std::vector<LiveThing>& things);
    void update();
    void receive(const std::shared_ptr<const RegionBlock>& block);
    void receive(const ActorData& model);
    void receive(const PictureRead& read) { models_.receive(read); }
    void receive(const PlantBlock& plants);
    void miss(const std::string& model);

    [[nodiscard]] bool isOpen() const { return place_ != nullptr; }
    [[nodiscard]] const OpenPlace& place() const { return *place_; }
    [[nodiscard]] const WorldInfo& info() const { return *place_->world; }
    [[nodiscard]] const WorldLimits& limits() const { return limits_; }
    [[nodiscard]] const stagekit::Vec3& eye() const { return eye_; }
    [[nodiscard]] float sight() const { return sight_; }
    [[nodiscard]] float detailSight() const { return sight_ * detail_.nearer; }
    [[nodiscard]] const ModelTable& models() const { return models_; }
    [[nodiscard]] const PlantStream& plants() const { return plants_; }
    [[nodiscard]] const LiveThings& live() const { return live_; }
    [[nodiscard]] const std::unordered_map<std::string, StockRef>& livePlaces() const {
        return livePlaces_;
    }
    [[nodiscard]] const std::set<std::string>& conditions() const { return conditions_; }
    [[nodiscard]] bool isPrepared();
    [[nodiscard]] Progress progress() const;
    [[nodiscard]] unsigned revision() const { return revision_; }
    [[nodiscard]] Version version() const { return {revision_, models_.revision(), changes_}; }

    [[nodiscard]] const std::vector<RegionId>& active() const { return active_; }
    [[nodiscard]] const Region& at(RegionId region) const { return loaded_.at(region); }
    [[nodiscard]] const Region* find(RegionId region) const;
    [[nodiscard]] std::optional<StockRef> find(std::string_view region, std::string_view id) const;
    [[nodiscard]] const stagekit::PlacedObject* object(const StockRef& ref) const;
    [[nodiscard]] bool mayShow(const Region& region) const;
    [[nodiscard]] bool isShown(const Region& region, std::uint32_t index);
    [[nodiscard]] bool isRemoved(const Region& region, std::uint32_t index) const;
    [[nodiscard]] const std::set<std::string, std::less<>>& lost() const { return lost_; }
    [[nodiscard]] bool isInReach(const Object& prop, float distance);
    [[nodiscard]] std::vector<StockRef> piecesUnder(const StockRef& head) const;

private:
    struct Reach {
        float distance = 0;
        float farthest = 0;
    };

    [[nodiscard]] Reach reachOf(const Region& region, std::uint32_t index,
                                const stagekit::Vec3& eye) const;
    [[nodiscard]] RegionReach reachAt(const stagekit::Vec3& eye, float ahead) const;
    enum class RoomGrowth : std::uint8_t { Open, Begun, Over };

    void choose();
    void arrange();
    [[nodiscard]] std::size_t costOf(RegionId region) const;
    void keepToLimit();
    void letGo();
    void activate(RegionId region);
    void deactivate(RegionId region);
    void linkHeads(RegionId id, Region& region);
    void linkOrphans(RegionId id);
    void join(const StockRef& child, const StockRef& head);
    void leaveHeads(RegionId id);
    void releaseChildren(RegionId id);
    void markWaiting();
    [[nodiscard]] std::optional<StockRef> headOf(RegionId region, const std::string& id) const;
    void markTaken();
    void markLive();
    [[nodiscard]] std::optional<StockRef> findLive(const std::string& id) const;
    [[nodiscard]] bool needsLive() const;
    void needLive();
    [[nodiscard]] bool isGone(std::string_view region, std::string_view id) const;
    void choosePlants();
    void rankRegions(std::span<const RegionId> regions);
    void rankFresh();
    void rankModels();
    void wishModels();
    [[nodiscard]] bool turned() const;
    [[nodiscard]] float rankOf(const RegionBlock::Spot& spot, const stagekit::Vec3& eye) const;
    [[nodiscard]] float rankIn(const Region& region, std::uint32_t index,
                               const stagekit::Vec3& eye) const;
    void needAt(const stagekit::Vec3& eye, std::span<const RegionId> regions, bool onlyFar);
    void dropRegions();

    IWorldSource& source_;
    WorldLimits limits_;
    WorldDetail detail_;
    std::shared_ptr<const OpenPlace> place_;
    const Scene* scene_ = nullptr;
    const TakenObjects* taken_ = nullptr;
    std::set<std::string> conditions_;
    ModelTable models_;
    PlantStream plants_;
    StandIns standIns_;
    LiveThings live_;
    std::unordered_map<std::string, StockRef> livePlaces_;
    bool hasNewLive_ = false;
    std::chrono::steady_clock::time_point liveNeeded_;
    std::chrono::steady_clock::time_point liveRanked_;
    std::unordered_map<RegionId, Region> loaded_;
    std::vector<RegionId> active_;
    std::set<RegionId> fresh_;
    std::vector<RegionId> wanted_;
    std::vector<RegionId> cut_;
    std::unordered_map<std::string_view, StockRef> heads_;
    std::unordered_multimap<std::string_view, StockRef> orphans_;
    std::vector<RegionId> targeted_;
    std::vector<StockRef> marked_;
    std::set<std::string, std::less<>> lost_;
    std::optional<stagekit::Vec3> chosenAt_;
    std::optional<stagekit::Vec3> target_;
    stagekit::Vec3 eye_;
    stagekit::Vec3 ahead_;
    stagekit::Vec3 rankedAhead_;
    float finest_ = 0;
    float sight_ = kWorldSight;
    std::size_t bytes_ = 0;
    std::uint64_t now_ = 0;
    std::optional<unsigned> takenSeen_;
    std::optional<unsigned> modelsSeen_;
    std::size_t shapeRoom_ = 0;
    RoomGrowth roomGrowth_ = RoomGrowth::Open;
    std::size_t sceneSeen_ = 0;
    unsigned revision_ = 0;
    unsigned changes_ = 0;
    std::chrono::steady_clock::time_point updated_;
    std::chrono::milliseconds pause_{0};
    bool stale_ = false;
    bool hasLeft_ = false;
    bool full_ = false;
};

}  // namespace stageforge
