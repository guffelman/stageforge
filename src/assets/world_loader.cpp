#include "assets/world_loader.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <functional>
#include <iterator>
#include <limits>
#include <system_error>
#include <utility>

#include "assets/layer_pictures.hpp"
#include "assets/prop_mesh.hpp"
#include "platform/thread_priority.hpp"
#include "scene/level.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "world/model_table.hpp"
#include "world/open_sea.hpp"
#include "world/plant_block.hpp"
#include "world/region_block.hpp"
#include "world/world_info.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

constexpr float kAimStep = 5;
constexpr float kAhead = 40;
constexpr unsigned kMostThreads = 8;
constexpr std::size_t kModelWeight = 16384;
constexpr int kBlockSide = 4;

std::size_t weightOf(const LoadEvent& event) {
    if (const auto* model = std::get_if<ActorData>(&event)) {
        return bytesOf(*model) + kModelWeight;
    }
    if (const auto* read = std::get_if<RegionRead>(&event)) {
        return read->block->bytes;
    }
    if (const auto* read = std::get_if<PlantsRead>(&event)) {
        return read->block->bytes();
    }
    if (const auto* read = std::get_if<PictureRead>(&event)) {
        return read->picture != nullptr ? bytesOf(*read->picture) : 0;
    }
    return 0;
}

bool isDrawable(const stagekit::WorldPicture& picture,
                const std::set<stagekit::PictureFormat>& blocks) {
    return picture.format == stagekit::PictureFormat::Rgba8 ||
           (blocks.contains(picture.format) && picture.width % kBlockSide == 0 &&
            picture.height % kBlockSide == 0);
}

stagekit::WorldPicture readPicture(const stagekit::IWorlds& worlds, const PictureOrder& order,
                                   const std::set<stagekit::PictureFormat>& blocks) {
    const bool isPacked = !order.isExact && !blocks.empty();
    stagekit::WorldPicture out = worlds.picture(order.key, {order.mostPixels, isPacked});
    if (!isDrawable(out, blocks)) {
        out = worlds.picture(order.key, {order.mostPixels, false});
    }
    if (!isDrawable(out, blocks)) {
        stagekit::fail("the picture {} comes in blocks this graphics card cannot take", order.key);
    }
    if (!isSound(out)) {
        stagekit::fail("the picture {} has levels of the wrong size", order.key);
    }
    return out;
}

std::uint8_t channelOf(const std::uint8_t* pixel, stagekit::PictureChannel channel) {
    switch (channel) {
        case stagekit::PictureChannel::Zero: return 0;
        case stagekit::PictureChannel::One: return 255;
        default: return pixel[static_cast<std::size_t>(channel)];
    }
}

stagekit::Image imageOf(const stagekit::WorldPicture& picture) {
    stagekit::Image out(picture.width, picture.height);
    const std::uint8_t* pixel = picture.levels.front().data();
    for (stagekit::Color& color : out.pixels) {
        std::ranges::transform(picture.channels, color.begin(),
                               [&](stagekit::PictureChannel one) { return channelOf(pixel, one); });
        pixel += color.size();
    }
    return out;
}

void readPalettes(const stagekit::IWorlds& worlds, stagekit::ModelAsset& asset) {
    for (stagekit::AssetMaterial& material : asset.materials) {
        if (!material.layers || !material.palette) {
            continue;
        }
        stagekit::AssetPicture& picture = asset.pictures.at(material.palette->picture);
        if (!picture.image.pixels.empty()) {
            continue;
        }
        try {
            picture.image = imageOf(readPicture(worlds, {.key = picture.key, .isExact = true}, {}));
        } catch (const std::exception& error) {
            asset.problems.push_back(std::format("palette {}: {}", picture.key, error.what()));
            material.palette.reset();
        }
    }
}

void dropExtraDirt(stagekit::ModelAsset& asset) {
    for (std::size_t at = 0; at < asset.materials.size(); ++at) {
        stagekit::AssetMaterial& material = asset.materials[at];
        if (!material.layers || !material.dirt) {
            continue;
        }
        if (const std::size_t count = pictureCount(material); count > kMostLayerPictures) {
            asset.problems.push_back(
                std::format("material {} has {} pictures of {}, so its dirt is left out", at, count,
                            kMostLayerPictures));
            material.dirt.reset();
        }
    }
}

fs::path oldOf(fs::path folder) { return folder += ".old"; }

void swapIn(const fs::path& draft, const fs::path& folder) {
    const fs::path old = oldOf(folder);
    const bool hadFiles = fs::exists(folder);
    if (hadFiles) {
        fs::remove_all(old);
        fs::rename(folder, old);
    }
    std::error_code problem;
    fs::rename(draft, folder, problem);
    if (problem) {
        std::error_code lost;
        if (hadFiles) {
            fs::rename(old, folder, lost);
        }
        stagekit::fail("the new files could not be moved to {}: {}{}", folder.string(),
                       problem.message(),
                       lost ? ". The files from before are in " + old.string() : std::string());
    }
    fs::remove_all(old, problem);
}

void writeMap(const stagekit::IWorlds& worlds, const std::string& place,
              const stagekit::PlaceEdits& edits, const fs::path& folder) {
    if (edits.empty()) {
        fs::remove_all(folder);
        fs::remove_all(oldOf(folder));
        return;
    }
    fs::create_directories(folder.parent_path());
    const stagekit::TemporaryFolder draft(folder.parent_path());
    worlds.write(place, edits, draft.path());
    if (!fs::is_directory(draft.path())) {
        stagekit::fail("the plugin left no files for {}", folder.filename().string());
    }
    swapIn(draft.path(), folder);
}

}  // namespace

WorldLoader::WorldLoader(std::function<void()> wake) : wake_(std::move(wake)) {}

WorldLoader::~WorldLoader() {
    finishWrites();
    {
        const std::scoped_lock lock(mutex_);
        stopping_ = true;
    }
    changed_.notify_all();
    for (std::thread& thread : threads_) {
        thread.join();
    }
}

void WorldLoader::use(const stagekit::IGame& game) {
    close();
    {
        const std::scoped_lock lock(mutex_);
        worlds_ = game.worlds();
        game_ = game.id();
        ++listing_;
        lists_.clear();
        lists_.emplace_back(PlaceList{});
        if (worlds_ == nullptr) {
            return;
        }
        addListing();
        const unsigned count =
            std::clamp(std::thread::hardware_concurrency() / 2, 1U, kMostThreads);
        while (threads_.size() < count) {
            threads_.emplace_back([this] {
                runInBackground();
                run();
            });
        }
    }
    changed_.notify_one();
}

void WorldLoader::takeBlocks(std::set<stagekit::PictureFormat> formats) {
    const std::scoped_lock lock(mutex_);
    blocks_ = std::move(formats);
}

std::set<stagekit::PictureFormat> WorldLoader::blocks() {
    const std::scoped_lock lock(mutex_);
    return blocks_;
}

void WorldLoader::listAgain() {
    {
        const std::scoped_lock lock(mutex_);
        if (worlds_ == nullptr) {
            return;
        }
        ++listing_;
        addListing();
    }
    changed_.notify_one();
}

void WorldLoader::addListing() {
    tasks_.push_back(
        [this, worlds = worlds_, id = game_, listing = listing_] { list(*worlds, id, listing); });
}

void WorldLoader::requireGame(const PlaceName& name) const {
    if (!has(name)) {
        stagekit::fail("{} is a place of another game, choose that game first", name.text());
    }
}

void WorldLoader::open(const PlaceName& name) {
    requireGame(name);
    close();
    {
        const std::scoped_lock lock(mutex_);
        tasks_.push_back([this, worlds = worlds_, name, request = request_] {
            if (name.isWorld()) {
                openWorld(*worlds, name, request);
            } else {
                load(*worlds, name, request);
            }
        });
    }
    changed_.notify_one();
}

void WorldLoader::close() {
    const std::scoped_lock lock(mutex_);
    ++request_;
    spots_.clear();
    taken_.clear();
    wanted_.clear();
    aim_.reset();
    orders_.clear();
    fetching_.clear();
    failures_ = {};
    lostPictures_ = {};
    partialModels_ = {};
    lostPlants_ = {};
    lostRegions_ = {};
    events_.clear();
    queued_ = 0;
    place_.reset();
    regions_.clear();
    reading_.clear();
    plants_.clear();
    planting_.reset();
    planted_.clear();
    errands_.clear();
    idle_.clear();
}

void WorldLoader::request(const ModelName& model) {
    {
        const std::scoped_lock lock(mutex_);
        if (place_ != nullptr || taken_.contains(keyOf(model)) ||
            std::ranges::find(wanted_, model) != wanted_.end()) {
            return;
        }
        std::erase_if(spots_, [&](const Spot& spot) { return spot.model == model; });
        spots_.push_back({{}, std::numeric_limits<float>::max(), model});
        wanted_.push_back(model);
    }
    changed_.notify_one();
}

void WorldLoader::aim(const stagekit::Vec3& eye, float sight) {
    {
        const std::scoped_lock lock(mutex_);
        if (spots_.empty() ||
            (aim_ && aim_->sight == sight && stagekit::length(aim_->eye - eye) < kAimStep)) {
            return;
        }
        aim_ = {eye, sight};
        sort();
    }
    changed_.notify_all();
}

void WorldLoader::sort() {
    std::map<ModelName, float> gaps;
    for (const Spot& spot : spots_) {
        const float gap = stagekit::length(spot.position - aim_->eye) - spot.farthest * aim_->sight;
        const auto [found, isNew] = gaps.emplace(spot.model, gap);
        found->second = std::min(found->second, gap);
    }
    std::vector<std::pair<float, ModelName>> order;
    for (const auto& [model, gap] : gaps) {
        if (gap < kAhead) {
            order.emplace_back(gap, model);
        }
    }
    std::ranges::sort(order, std::ranges::greater());
    wanted_.clear();
    for (const auto& [gap, model] : order) {
        wanted_.emplace_back(model);
    }
}

void WorldLoader::write(const PlaceName& name, const stagekit::PlaceEdits& edits,
                        const std::filesystem::path& folder) {
    requireGame(name);
    writeNow(*worlds_, name.place, edits, folder);
}

void WorldLoader::writeNow(const stagekit::IWorlds& worlds, const std::string& place,
                           const stagekit::PlaceEdits& edits, const std::filesystem::path& folder) {
    try {
        writeMap(worlds, place, edits, folder);
    } catch (const std::exception& error) {
        const std::scoped_lock lock(mutex_);
        writeProblems_.insert_or_assign(folder, error.what());
        throw;
    }
    const std::scoped_lock lock(mutex_);
    writeProblems_.erase(folder);
}

void WorldLoader::writeLater(const PlaceName& name, stagekit::PlaceEdits edits,
                             std::filesystem::path folder) {
    requireGame(name);
    {
        const std::scoped_lock lock(mutex_);
        writes_.push_back([this, worlds = worlds_, place = name.place, edits = std::move(edits),
                           folder = std::move(folder)] {
            try {
                writeNow(*worlds, place, edits, folder);
            } catch (const std::exception& error) {
                const std::scoped_lock lock(mutex_);
                lists_.emplace_back(LoadFailed{
                    std::format("your changes are safe in the project, but the game's files "
                                "could not be written: {}",
                                error.what())});
            }
        });
    }
    changed_.notify_one();
}

void WorldLoader::finishWrites() {
    std::unique_lock lock(mutex_);
    written_.wait(lock, [&] { return writes_.empty() && writers_ == 0; });
}

std::string WorldLoader::writeProblem(const std::filesystem::path& folder) {
    const std::scoped_lock lock(mutex_);
    const auto found = writeProblems_.find(folder);
    return found != writeProblems_.end() ? found->second : std::string();
}

bool WorldLoader::writing() {
    const std::scoped_lock lock(mutex_);
    return !writes_.empty() || writers_ > 0;
}

void WorldLoader::readRegions(std::vector<RegionId> nearestFirst) {
    {
        const std::scoped_lock lock(mutex_);
        std::erase_if(nearestFirst, [&](RegionId region) { return reading_.contains(region); });
        regions_.assign(nearestFirst.begin(), nearestFirst.end());
    }
    changed_.notify_all();
}

void WorldLoader::ease(bool isMoving) {
    {
        const std::scoped_lock lock(mutex_);
        if (std::exchange(isMoving_, isMoving) == isMoving) {
            return;
        }
    }
    changed_.notify_all();
}

void WorldLoader::setMostAtOnce(std::size_t bytes) {
    const std::scoped_lock lock(mutex_);
    mostAtOnce_ = bytes;
}

void WorldLoader::setFirstStep(std::size_t step) {
    const std::scoped_lock lock(mutex_);
    firstStep_ = step;
}

void WorldLoader::loadModels(std::vector<ModelName> nearestFirst) {
    {
        const std::scoped_lock lock(mutex_);
        std::erase_if(nearestFirst,
                      [&](const ModelName& model) { return taken_.contains(keyOf(model)); });
        std::ranges::reverse(nearestFirst);
        wanted_ = std::move(nearestFirst);
    }
    changed_.notify_all();
}

void WorldLoader::loadPictures(std::vector<PictureOrder> nearestFirst) {
    {
        const std::scoped_lock lock(mutex_);
        std::erase_if(nearestFirst,
                      [&](const PictureOrder& order) { return fetching_.contains(order); });
        orders_.assign(std::make_move_iterator(nearestFirst.begin()),
                       std::make_move_iterator(nearestFirst.end()));
    }
    changed_.notify_all();
}

void WorldLoader::dropModel(const std::string& model) {
    const std::scoped_lock lock(mutex_);
    events_.emplace_back(ModelDropped{model});
}

void WorldLoader::readPlants(std::vector<RegionId> nearestFirst) {
    {
        const std::scoped_lock lock(mutex_);
        std::erase_if(nearestFirst, [&](RegionId region) {
            return planting_ == region || planted_.contains(region);
        });
        plants_.assign(nearestFirst.begin(), nearestFirst.end());
    }
    changed_.notify_one();
}

void WorldLoader::dropPlants(RegionId region) {
    const std::scoped_lock lock(mutex_);
    events_.emplace_back(PlantsDropped{region});
}

void WorldLoader::later(Errand errand) {
    {
        const std::scoped_lock lock(mutex_);
        errands_.push_back(std::move(errand));
    }
    changed_.notify_one();
}

void WorldLoader::whenIdle(Errand errand) {
    {
        const std::scoped_lock lock(mutex_);
        idle_.push_back(std::move(errand));
    }
    changed_.notify_one();
}

void WorldLoader::queue(LoadEvent event) {
    if (place_ != nullptr) {
        queued_ += weightOf(event);
    }
    events_.push_back(std::move(event));
}

std::vector<LoadEvent> WorldLoader::takeEvents() {
    std::unique_lock lock(mutex_);
    std::vector<LoadEvent> out = std::exchange(lists_, {});
    std::size_t weight = 0;
    auto last = events_.begin();
    while (last != events_.end() && (place_ == nullptr || weight < mostAtOnce_)) {
        if (place_ != nullptr) {
            const std::size_t bytes = weightOf(*last);
            weight += bytes;
            queued_ -= std::min(queued_, bytes);
            if (const auto* read = std::get_if<RegionRead>(&*last)) {
                reading_.erase(read->block->region);
            } else if (const auto* plants = std::get_if<PlantsRead>(&*last)) {
                planted_.erase(plants->block->region);
            } else if (const auto* model = std::get_if<ActorData>(&*last)) {
                taken_.erase(model->key);
            } else if (const auto* missing = std::get_if<ModelMissing>(&*last)) {
                taken_.erase(missing->model);
            } else if (const auto* picture = std::get_if<PictureRead>(&*last)) {
                fetching_.erase(picture->order);
            }
        }
        ++last;
    }
    std::move(events_.begin(), last, std::back_inserter(out));
    events_.erase(events_.begin(), last);
    const bool hasMore = !events_.empty();
    lock.unlock();
    changed_.notify_all();
    if (hasMore) {
        wake_();
    }
    return out;
}

bool WorldLoader::busy() {
    const std::scoped_lock lock(mutex_);
    return working_ > runners_ + idlers_ || hasLoads() || !events_.empty() || !lists_.empty();
}

WorldLoader::Work WorldLoader::nextWork() {
    std::unique_lock lock(mutex_);
    changed_.wait(lock, [&] { return stopping_ || (hasWork() && working_ < mostWorking()); });
    if (stopping_) {
        return {};
    }
    ++working_;
    if (!writes_.empty() && writers_ == 0) {
        ++writers_;
        Work write = std::move(writes_.front());
        writes_.pop_front();
        return [this, write = std::move(write)] {
            write();
            {
                const std::scoped_lock lock(mutex_);
                --writers_;
            }
            changed_.notify_one();
            written_.notify_all();
        };
    }
    if (!tasks_.empty()) {
        Work out = std::move(tasks_.front());
        tasks_.pop_front();
        return out;
    }
    const bool isIdle = regions_.empty() && wanted_.empty() && orders_.empty();
    if (!errands_.empty() && (runners_ == 0 || isIdle)) {
        return errandWork(errands_, runners_);
    }
    if (!hasLoads() && canIdle()) {
        return errandWork(idle_, idlers_);
    }
    if (!plants_.empty() && !planting_) {
        return plantWork();
    }
    const bool prefersRegions = readers_ < std::max<std::size_t>(threads_.size() / 2, 1);
    if (!regions_.empty() && (prefersRegions || (wanted_.empty() && orders_.empty()))) {
        return regionWork();
    }
    if (prefersPictures()) {
        return pictureWork();
    }
    if (wanted_.empty()) {
        return [] {};
    }
    ModelName model = std::move(wanted_.back());
    wanted_.pop_back();
    std::erase_if(spots_, [&](const Spot& spot) { return spot.model == model; });
    taken_.insert(keyOf(model));
    return modelWork(std::move(model));
}

bool WorldLoader::prefersPictures() const {
    return !orders_.empty() &&
           (wanted_.empty() || painters_ < std::max<std::size_t>(threads_.size() / 2, 1));
}

WorldLoader::Work WorldLoader::pictureWork() {
    PictureOrder order = std::move(orders_.front());
    orders_.pop_front();
    fetching_.insert(order);
    ++painters_;
    return [this, worlds = worlds_, order = std::move(order), request = request_] {
        loadPicture(*worlds, order, request);
        const std::scoped_lock lock(mutex_);
        --painters_;
    };
}

WorldLoader::Work WorldLoader::regionWork() {
    const RegionId region = regions_.front();
    regions_.pop_front();
    reading_.insert(region);
    ++readers_;
    return [this, worlds = worlds_, place = place_, region, request = request_] {
        readRegion(*worlds, *place, region, request);
        const std::scoped_lock lock(mutex_);
        --readers_;
    };
}

WorldLoader::Work WorldLoader::plantWork() {
    planting_ = plants_.front();
    plants_.pop_front();
    return [this, worlds = worlds_, place = place_, region = *planting_, request = request_] {
        readScatter(*worlds, *place, region, request);
    };
}

WorldLoader::Work WorldLoader::errandWork(std::deque<Errand>& queue, std::size_t& runners) {
    Errand errand = std::move(queue.front());
    queue.pop_front();
    ++runners;
    return [this, &runners, worlds = worlds_, errand = std::move(errand), request = request_] {
        LoadEvent event = LoadFailed{};
        try {
            event = ErrandDone{errand(*worlds)};
        } catch (const std::exception& error) {
            event = LoadFailed{error.what()};
        }
        const std::scoped_lock lock(mutex_);
        --runners;
        if (request == request_) {
            this->queue(std::move(event));
        }
    };
}

WorldLoader::Work WorldLoader::modelWork(ModelName model) {
    return [this, worlds = worlds_, model = std::move(model), request = request_,
            firstStep = place_ != nullptr ? std::optional(firstStep_) : std::nullopt] {
        loadModel(*worlds, model, request, firstStep);
    };
}

void WorldLoader::run() {
    while (const Work work = nextWork()) {
        try {
            work();
        } catch (...) {
            const std::scoped_lock lock(mutex_);
            events_.emplace_back(LoadFailed{"the plugin of " + game_ + " stopped with an error"});
            events_.emplace_back(StageFinished{});
        }
        {
            const std::scoped_lock lock(mutex_);
            --working_;
            if (working_ == 0 && wanted_.empty() && orders_.empty()) {
                reportFailures();
            }
        }
        wake_();
    }
}

void WorldLoader::reportFailures() {
    const auto report = [&](Failures& failures, std::string_view what) {
        const auto [count, first] = std::exchange(failures, {});
        if (count > 0) {
            events_.emplace_back(LoadFailed{
                count == 1 ? first
                           : std::format("{} {} could not be read, {}", count, what, first)});
        }
    };
    report(failures_, "models");
    report(lostPictures_, "pictures");
    if (const auto [count, first] = std::exchange(partialModels_, {}); count > 0) {
        events_.emplace_back(LoadNote{
            std::format("{} parts of models are drawn without something the game has, such as {}",
                        count, first)});
    }
    report(lostPlants_, "patches of plants");
    report(lostRegions_, "parts of the world");
}

std::shared_ptr<const WorldInfo> WorldLoader::infoOf(const stagekit::IWorlds& worlds) {
    const std::scoped_lock lock(infoMutex_);
    if (infoFrom_ != &worlds) {
        auto info = std::make_shared<WorldInfo>();
        info->regions = RegionIndex(worlds.regions());
        if (info->regions.size() > 0) {
            info->spots = worlds.spots();
            info->areas = AreaBook(worlds.areaLevels(), worlds.areas());
            info->kinds = worlds.kinds();
            if (const stagekit::IWorldLayers* layers = worlds.layers()) {
                info->layers = layers->layers();
            }
            info->waters = worlds.waters();
            info->waterColors = worlds.waterColors();
            info->looks = worlds.looks();
            info->hasMarkers = worlds.markers() != nullptr;
            info->openSea = openSeaOf(*info);
        }
        info_ = std::move(info);
        infoFrom_ = &worlds;
    }
    return info_;
}

void WorldLoader::list(const stagekit::IWorlds& worlds, const std::string& game, unsigned listing) {
    LoadEvent event = LoadFailed{};
    try {
        PlaceList out;
        const auto info = infoOf(worlds);
        const bool hasWorld = info->regions.size() > 0;
        if (hasWorld) {
            out.places.push_back({.stage = PlaceName{game, {}}.text(),
                                  .title = "Whole world",
                                  .objects = info->regions.objects()});
        }
        for (stagekit::PlaceInfo& place : worlds.places()) {
            if (!stagekit::isFolderName(place.id)) {
                stagekit::fail("{} cannot be the id of a place, use letters, numbers, - and _",
                               place.id);
            }
            out.places.push_back({PlaceName{game, place.id}.text(), std::move(place.title),
                                  place.objects, hasWorld, std::move(place.group)});
        }
        event = std::move(out);
    } catch (const std::exception& error) {
        event = LoadFailed{error.what()};
    }
    const std::scoped_lock lock(mutex_);
    if (listing == listing_) {
        lists_.push_back(std::move(event));
    }
}

void WorldLoader::openWorld(const stagekit::IWorlds& worlds, const PlaceName& name,
                            unsigned request) {
    std::vector<LoadEvent> events;
    std::shared_ptr<const OpenPlace> open;
    try {
        const auto info = infoOf(worlds);
        if (info->regions.size() == 0) {
            stagekit::fail("this game has no whole world to open");
        }
        OpenPlace opened = stageforge::openWorld(name, info, info->regions.bounds(),
                                                 worlds.weathers(), worlds.worldLight());
        opened.axes = PlaceAxes(worlds.axes());
        open = std::make_shared<const OpenPlace>(std::move(opened));
        events.emplace_back(PlaceOpened{open, emptyScene(name)});
        if (info->regions.broken() > 0) {
            events.emplace_back(LoadFailed{
                std::format("{} regions name a parent that is not there", info->regions.broken())});
        }
    } catch (const std::exception& error) {
        events.emplace_back(LoadFailed{error.what()});
    }
    events.emplace_back(StageFinished{});
    const std::scoped_lock lock(mutex_);
    if (request == request_) {
        place_ = open;
        std::ranges::move(events, std::back_inserter(events_));
    }
}

void WorldLoader::readRegion(const stagekit::IWorlds& worlds, const OpenPlace& place,
                             RegionId region, unsigned request) {
    const std::string& id = place.world->regions.at(region).id;
    std::shared_ptr<const RegionBlock> block;
    std::string problem;
    try {
        block = buildBlock(region, worlds.read(id), place);
    } catch (const std::exception& error) {
        problem = std::format("region {} could not be read: {}", id, error.what());
        block = std::make_shared<const RegionBlock>(RegionBlock{.region = region, .isRead = false});
    }
    const std::scoped_lock lock(mutex_);
    if (request != request_) {
        return;
    }
    if (!block->isRead && lostRegions_.count++ == 0) {
        lostRegions_.first = problem;
    }
    queue(RegionRead{std::move(block)});
}

void WorldLoader::readScatter(const stagekit::IWorlds& worlds, const OpenPlace& place,
                              RegionId region, unsigned request) {
    const std::string& id = place.world->regions.at(region).id;
    std::shared_ptr<const PlantBlock> block;
    std::string problem;
    try {
        block = buildPlants(region, worlds.scattered(id), place);
        if (!block->problems.empty()) {
            problem = block->problems.front();
        }
    } catch (const std::exception& error) {
        problem = error.what();
        block = buildPlants(region, {}, place);
    }
    const std::scoped_lock lock(mutex_);
    if (request != request_) {
        return;
    }
    planting_.reset();
    planted_.insert(region);
    if (!problem.empty()) {
        if (lostPlants_.count++ == 0) {
            lostPlants_.first = std::format("region {}: {}", id, problem);
        }
    }
    queue(PlantsRead{std::move(block)});
}

void WorldLoader::load(const stagekit::IWorlds& worlds, const PlaceName& name, unsigned request) {
    std::vector<LoadEvent> events;
    std::vector<Spot> spots;
    std::set<std::string, std::less<>> missing;
    try {
        stagekit::Place place = worlds.open(name.place);
        if (const std::size_t lost = std::erase_if(place.objects, std::not_fn(hasSpot))) {
            place.problems.push_back(std::format("{} objects have no position", lost));
        }
        OpenPlace opened = openPlace(name, place, worlds.weathers(), worlds.worldLight());
        opened.axes = PlaceAxes(worlds.axes());
        const auto open = std::make_shared<const OpenPlace>(std::move(opened));
        for (const stagekit::PlaceModel& model : place.models) {
            if (!model.readable) {
                missing.insert(model.id);
            }
        }
        for (const stagekit::PlacedObject& object : place.objects) {
            if (!missing.contains(object.model)) {
                spots.push_back(
                    {object.position, object.farthest, {object.model, object.variation}});
            }
        }
        events.emplace_back(PlaceOpened{open, sceneOf(*open, place)});
        for (const std::string& problem : place.problems) {
            events.emplace_back(LoadFailed{problem});
        }
        events.emplace_back(StageFinished{});
    } catch (const std::exception& error) {
        events.emplace_back(LoadFailed{error.what()});
        events.emplace_back(StageFinished{});
    }
    const std::scoped_lock lock(mutex_);
    if (request == request_) {
        spots_ = std::move(spots);
        taken_ = std::move(missing);
        std::ranges::move(events, std::back_inserter(events_));
    }
}

void WorldLoader::loadPicture(const stagekit::IWorlds& worlds, const PictureOrder& order,
                              unsigned request) {
    PictureRead read{.order = order};
    std::string problem;
    try {
        read.picture =
            std::make_shared<const stagekit::WorldPicture>(readPicture(worlds, order, blocks()));
    } catch (const std::exception& error) {
        problem = error.what();
    }
    const std::scoped_lock lock(mutex_);
    if (request != request_) {
        return;
    }
    if (read.picture == nullptr && lostPictures_.count++ == 0) {
        lostPictures_.first = problem;
    }
    queue(std::move(read));
}

void WorldLoader::loadModel(const stagekit::IWorlds& worlds, const ModelName& model,
                            unsigned request, std::optional<std::size_t> firstStep) {
    try {
        stagekit::ModelAsset asset = firstStep ? worlds.shape(model.id, model.variation)
                                               : worlds.model(model.id, model.variation);
        readPalettes(worlds, asset);
        dropExtraDirt(asset);
        ActorData data = propData(keyOf(model), asset, Steps::All, firstStep.value_or(0));
        const std::scoped_lock lock(mutex_);
        if (request == request_) {
            queue(std::move(data));
            for (const std::string& problem : asset.problems) {
                if (partialModels_.count++ == 0) {
                    partialModels_.first = std::format("{}: {}", model.id, problem);
                }
            }
        }
    } catch (const std::exception& error) {
        const std::scoped_lock lock(mutex_);
        if (request != request_) {
            return;
        }
        if (place_ != nullptr) {
            queue(ModelMissing{keyOf(model)});
        }
        if (failures_.count++ == 0) {
            failures_.first = std::format("{}: {}", model.id, error.what());
        }
    }
}

}  // namespace stageforge
