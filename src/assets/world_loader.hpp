#pragma once

#include <algorithm>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "assets/load_events.hpp"
#include "assets/model_name.hpp"
#include "stagekit/plugin/game.hpp"
#include "world/errands.hpp"
#include "world/world_source.hpp"

namespace stageforge {

class WorldLoader final : public IWorldSource, public IErrands {
public:
    explicit WorldLoader(std::function<void()> wake);
    ~WorldLoader() override;
    WorldLoader(const WorldLoader&) = delete;
    WorldLoader& operator=(const WorldLoader&) = delete;

    void use(const stagekit::IGame& game);
    void takeBlocks(std::set<stagekit::PictureFormat> formats);
    void listAgain();
    void open(const PlaceName& name);
    void close();
    void request(const ModelName& model);
    void aim(const stagekit::Vec3& eye, float sight);
    void write(const PlaceName& name, const stagekit::PlaceEdits& edits,
               const std::filesystem::path& folder);
    void writeLater(const PlaceName& name, stagekit::PlaceEdits edits,
                    std::filesystem::path folder);
    void finishWrites();
    void ease(bool isMoving);
    void setMostAtOnce(std::size_t bytes);
    void setFirstStep(std::size_t step);

    void readRegions(std::vector<RegionId> nearestFirst) override;
    void loadModels(std::vector<ModelName> nearestFirst) override;
    void loadPictures(std::vector<PictureOrder> nearestFirst) override;
    void dropModel(const std::string& model) override;
    void readPlants(std::vector<RegionId> nearestFirst) override;
    void dropPlants(RegionId region) override;
    void later(Errand errand) override;
    void whenIdle(Errand errand) override;

    [[nodiscard]] bool has(const PlaceName& name) const {
        return worlds_ != nullptr && name.game == game_;
    }
    [[nodiscard]] std::vector<LoadEvent> takeEvents();
    [[nodiscard]] bool busy();
    [[nodiscard]] bool writing();
    [[nodiscard]] std::string writeProblem(const std::filesystem::path& folder);
    [[nodiscard]] const stagekit::IWorlds* worlds() const { return worlds_; }

private:
    using Work = std::function<void()>;
    static constexpr std::size_t kMostQueued = std::size_t{256} << 20U;
    struct Spot {
        stagekit::Vec3 position;
        float farthest = 0;
        ModelName model;
    };
    struct Aim {
        stagekit::Vec3 eye;
        float sight = 0;
    };
    struct Failures {
        std::size_t count = 0;
        std::string first;
    };

    void requireGame(const PlaceName& name) const;
    void writeNow(const stagekit::IWorlds& worlds, const std::string& place,
                  const stagekit::PlaceEdits& edits, const std::filesystem::path& folder);
    void run();
    [[nodiscard]] Work nextWork();
    [[nodiscard]] Work modelWork(ModelName model);
    [[nodiscard]] Work regionWork();
    [[nodiscard]] Work pictureWork();
    [[nodiscard]] Work plantWork();
    [[nodiscard]] std::set<stagekit::PictureFormat> blocks();
    [[nodiscard]] bool prefersPictures() const;
    [[nodiscard]] Work errandWork(std::deque<Errand>& queue, std::size_t& runners);
    [[nodiscard]] bool hasLoads() const {
        const bool hasRoom = queued_ < kMostQueued;
        return !tasks_.empty() || (!writes_.empty() && writers_ == 0) ||
               (hasRoom && (!wanted_.empty() || !regions_.empty() || !orders_.empty() ||
                            (!plants_.empty() && !planting_)));
    }
    [[nodiscard]] bool canIdle() const {
        return !idle_.empty() && idlers_ < std::max<std::size_t>(threads_.size() / 2, 1);
    }
    [[nodiscard]] bool hasWork() const { return hasLoads() || !errands_.empty() || canIdle(); }
    [[nodiscard]] std::size_t mostWorking() const {
        return isMoving_ ? (threads_.size() + 1) / 2 : threads_.size();
    }
    [[nodiscard]] std::shared_ptr<const WorldInfo> infoOf(const stagekit::IWorlds& worlds);
    void openWorld(const stagekit::IWorlds& worlds, const PlaceName& name, unsigned request);
    void readRegion(const stagekit::IWorlds& worlds, const OpenPlace& place, RegionId region,
                    unsigned request);
    void readScatter(const stagekit::IWorlds& worlds, const OpenPlace& place, RegionId region,
                     unsigned request);
    void addListing();
    void list(const stagekit::IWorlds& worlds, const std::string& game, unsigned listing);
    void load(const stagekit::IWorlds& worlds, const PlaceName& name, unsigned request);
    void loadModel(const stagekit::IWorlds& worlds, const ModelName& model, unsigned request,
                   std::optional<std::size_t> firstStep);
    void loadPicture(const stagekit::IWorlds& worlds, const PictureOrder& order, unsigned request);
    void sort();
    void queue(LoadEvent event);
    void reportFailures();

    std::function<void()> wake_;
    const stagekit::IWorlds* worlds_ = nullptr;
    std::string game_;

    std::mutex mutex_;
    std::condition_variable changed_;
    std::condition_variable written_;
    bool stopping_ = false;
    bool isMoving_ = false;
    std::size_t firstStep_ = 0;
    std::size_t mostAtOnce_ = std::size_t{1} << 20U;
    unsigned listing_ = 0;
    unsigned request_ = 0;
    std::size_t working_ = 0;
    std::size_t readers_ = 0;
    std::size_t writers_ = 0;
    std::size_t runners_ = 0;
    std::size_t idlers_ = 0;
    std::deque<Work> tasks_;
    std::deque<Errand> errands_;
    std::deque<Errand> idle_;
    std::deque<Work> writes_;
    std::map<std::filesystem::path, std::string> writeProblems_;
    std::shared_ptr<const OpenPlace> place_;
    std::deque<RegionId> regions_;
    std::set<RegionId> reading_;
    std::deque<RegionId> plants_;
    std::optional<RegionId> planting_;
    std::set<RegionId> planted_;
    std::vector<Spot> spots_;
    std::set<std::string, std::less<>> taken_;
    std::vector<ModelName> wanted_;
    std::deque<PictureOrder> orders_;
    std::set<PictureOrder> fetching_;
    std::size_t painters_ = 0;
    std::set<stagekit::PictureFormat> blocks_;
    std::optional<Aim> aim_;
    Failures failures_;
    Failures lostPictures_;
    Failures partialModels_;
    Failures lostPlants_;
    Failures lostRegions_;
    std::vector<LoadEvent> lists_;
    std::vector<LoadEvent> events_;
    std::size_t queued_ = 0;
    std::vector<std::thread> threads_;

    std::mutex infoMutex_;
    const stagekit::IWorlds* infoFrom_ = nullptr;
    std::shared_ptr<const WorldInfo> info_;
};

}  // namespace stageforge
