#pragma once

#include <condition_variable>
#include <deque>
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
#include "stagekit/plugin/game.hpp"

namespace stageforge {

class WorldLoader {
public:
    explicit WorldLoader(std::function<void()> wake);
    ~WorldLoader();
    WorldLoader(const WorldLoader&) = delete;
    WorldLoader& operator=(const WorldLoader&) = delete;

    void use(const stagekit::IGame& game);
    void listAgain();
    void open(const PlaceName& name);
    void close();
    void request(const std::string& model);
    void aim(const stagekit::Vec3& eye, float sight);
    void write(const PlaceName& name, const stagekit::PlaceEdits& edits,
               const std::filesystem::path& folder) const;
    [[nodiscard]] bool has(const PlaceName& name) const {
        return worlds_ != nullptr && name.game == game_;
    }
    [[nodiscard]] std::vector<LoadEvent> takeEvents();
    [[nodiscard]] bool busy();

private:
    using Work = std::function<void()>;
    struct Spot {
        stagekit::Vec3 position;
        float farthest = 0;
        std::string model;
    };
    struct Aim {
        stagekit::Vec3 eye;
        float sight = 0;
    };
    struct Failures {
        std::size_t count = 0;
        std::string first;
    };

    void run();
    [[nodiscard]] Work nextWork();
    [[nodiscard]] Work modelWork(std::string model);
    void addListing();
    void list(const stagekit::IWorlds& worlds, const std::string& game, unsigned listing);
    void load(const stagekit::IWorlds& worlds, const PlaceName& name, unsigned request);
    void loadModel(const stagekit::IWorlds& worlds, const std::string& model, unsigned request);
    void sort();
    void reportFailures();

    std::function<void()> wake_;
    const stagekit::IWorlds* worlds_ = nullptr;
    std::string game_;

    std::mutex mutex_;
    std::condition_variable changed_;
    bool stopping_ = false;
    unsigned listing_ = 0;
    unsigned request_ = 0;
    std::size_t working_ = 0;
    std::deque<Work> tasks_;
    std::vector<Spot> spots_;
    std::set<std::string, std::less<>> taken_;
    std::vector<std::string> wanted_;
    std::optional<Aim> aim_;
    Failures failures_;
    std::vector<LoadEvent> lists_;
    std::vector<LoadEvent> events_;
    std::vector<std::thread> threads_;
};

}  // namespace stageforge
