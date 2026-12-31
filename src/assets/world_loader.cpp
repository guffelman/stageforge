#include "assets/world_loader.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <functional>
#include <iterator>
#include <limits>
#include <utility>

#include "assets/prop_mesh.hpp"
#include "scene/level.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

constexpr float kAimStep = 5;
constexpr float kAhead = 40;
constexpr unsigned kMostThreads = 8;

bool hasSpot(const stagekit::PlacedObject& object) {
    const auto& [x, y, z] = object.position;
    const auto& scale = object.scale;
    return std::isfinite(x + y + z) && std::isfinite(scale.x + scale.y + scale.z) &&
           std::ranges::all_of(object.turn, [](float part) { return std::isfinite(part); });
}

}  // namespace

WorldLoader::WorldLoader(std::function<void()> wake) : wake_(std::move(wake)) {}

WorldLoader::~WorldLoader() {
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
            threads_.emplace_back([this] { run(); });
        }
    }
    changed_.notify_one();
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

void WorldLoader::open(const PlaceName& name) {
    if (!has(name)) {
        stagekit::fail("{} is a place of another game, choose that game first", name.text());
    }
    close();
    {
        const std::scoped_lock lock(mutex_);
        tasks_.push_back(
            [this, worlds = worlds_, name, request = request_] { load(*worlds, name, request); });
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
    failures_ = {};
    events_.clear();
}

void WorldLoader::request(const std::string& model) {
    {
        const std::scoped_lock lock(mutex_);
        if (taken_.contains(model) || std::ranges::find(wanted_, model) != wanted_.end()) {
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
    std::map<std::string_view, float> gaps;
    for (const Spot& spot : spots_) {
        const float gap = stagekit::length(spot.position - aim_->eye) - spot.farthest * aim_->sight;
        const auto [found, isNew] = gaps.emplace(spot.model, gap);
        found->second = std::min(found->second, gap);
    }
    std::vector<std::pair<float, std::string_view>> order;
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
                        const std::filesystem::path& folder) const {
    if (!has(name)) {
        stagekit::fail("{} is a place of another game, choose that game first", name.text());
    }
    worlds_->write(name.place, edits, folder);
}

std::vector<LoadEvent> WorldLoader::takeEvents() {
    const std::scoped_lock lock(mutex_);
    std::vector<LoadEvent> out = std::exchange(lists_, {});
    std::ranges::move(std::exchange(events_, {}), std::back_inserter(out));
    return out;
}

bool WorldLoader::busy() {
    const std::scoped_lock lock(mutex_);
    return working_ > 0 || !tasks_.empty() || !wanted_.empty() || !events_.empty() ||
           !lists_.empty();
}

WorldLoader::Work WorldLoader::nextWork() {
    std::unique_lock lock(mutex_);
    changed_.wait(lock, [&] { return stopping_ || !tasks_.empty() || !wanted_.empty(); });
    if (stopping_) {
        return {};
    }
    ++working_;
    if (!tasks_.empty()) {
        Work out = std::move(tasks_.front());
        tasks_.pop_front();
        return out;
    }
    std::string model = std::move(wanted_.back());
    wanted_.pop_back();
    std::erase_if(spots_, [&](const Spot& spot) { return spot.model == model; });
    taken_.insert(model);
    return modelWork(std::move(model));
}

WorldLoader::Work WorldLoader::modelWork(std::string model) {
    return [this, worlds = worlds_, model = std::move(model), request = request_] {
        loadModel(*worlds, model, request);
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
            if (working_ == 0 && wanted_.empty() && failures_.count > 0) {
                reportFailures();
            }
        }
        wake_();
    }
}

void WorldLoader::reportFailures() {
    const auto [count, first] = std::exchange(failures_, {});
    events_.emplace_back(LoadFailed{
        count == 1 ? first : std::format("{} models could not be read, {}", count, first)});
}

void WorldLoader::list(const stagekit::IWorlds& worlds, const std::string& game, unsigned listing) {
    LoadEvent event = LoadFailed{};
    try {
        PlaceList out;
        for (stagekit::PlaceInfo& place : worlds.places()) {
            if (!stagekit::isFolderName(place.id)) {
                stagekit::fail("{} cannot be the id of a place, use letters, numbers, - and _",
                               place.id);
            }
            out.places.push_back(
                {PlaceName{game, place.id}.text(), std::move(place.title), place.objects});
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

void WorldLoader::load(const stagekit::IWorlds& worlds, const PlaceName& name, unsigned request) {
    std::vector<LoadEvent> events;
    std::vector<Spot> spots;
    std::set<std::string, std::less<>> missing;
    try {
        stagekit::Place place = worlds.open(name.place);
        if (const std::size_t lost = std::erase_if(place.objects, std::not_fn(hasSpot))) {
            place.problems.push_back(std::format("{} objects have no position", lost));
        }
        const auto open = std::make_shared<const OpenPlace>(
            openPlace(name, place, worlds.weathers()));
        for (const stagekit::PlaceModel& model : place.models) {
            if (!model.readable) {
                missing.insert(model.id);
            }
        }
        for (const stagekit::PlacedObject& object : place.objects) {
            if (!missing.contains(object.model)) {
                spots.push_back({object.position, object.farthest, object.model});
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

void WorldLoader::loadModel(const stagekit::IWorlds& worlds, const std::string& model,
                            unsigned request) {
    try {
        ActorData data = propData(model, worlds.model(model));
        const std::scoped_lock lock(mutex_);
        if (request == request_) {
            events_.emplace_back(std::move(data));
        }
    } catch (const std::exception& error) {
        const std::scoped_lock lock(mutex_);
        if (request == request_ && failures_.count++ == 0) {
            failures_.first = std::format("{}: {}", model, error.what());
        }
    }
}

}  // namespace stageforge
