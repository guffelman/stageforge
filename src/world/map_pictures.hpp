#pragma once

#include <compare>
#include <cstddef>
#include <cstdint>
#include <future>
#include <map>
#include <memory>
#include <mutex>
#include <string>

#include "assets/surface_color.hpp"
#include "stagekit/plugin/worlds.hpp"
#include "world/keep_order.hpp"

namespace stageforge {

struct PictureNeed {
    std::string key;
    float cut = 0;
    float side = 0;
    bool isWhole = false;
};

class MapPictures {
public:
    using Levels = std::shared_ptr<const PictureLevels::Levels>;
    struct Count {
        std::size_t loaded = 0;
        std::size_t missing = 0;
        std::size_t bytes = 0;
        std::string problem;
    };

    explicit MapPictures(std::size_t limit) : limit_(limit) {}

    [[nodiscard]] Levels get(const stagekit::IWorlds& worlds, const PictureNeed& need);
    [[nodiscard]] Count count() const;

private:
    struct Id {
        std::string key;
        float cut = 0;
        auto operator<=>(const Id&) const = default;
    };
    struct Slot {
        std::shared_future<Levels> levels;
        std::uint64_t order = 0;
        float enoughFor = 0;
    };
    struct Answer {
        Levels levels;
        float enoughFor = 0;
        double seconds = 0;
    };

    [[nodiscard]] Answer load(const stagekit::IWorlds& worlds, const PictureNeed& need);
    void keep(const Id& id, std::uint64_t order, const Answer& answer);

    std::size_t limit_;
    mutable std::mutex mutex_;
    std::map<Id, Slot> slots_;
    KeepOrder<Id> order_;
    std::uint64_t reads_ = 0;
    Count count_;
};

}  // namespace stageforge
