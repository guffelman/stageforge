#include "world/link_finder.hpp"

#include <exception>
#include <utility>

namespace stageforge {
namespace {

using stagekit::Bounds;
using stagekit::Vec3;

constexpr float kFirstReach = 50;
constexpr float kReachStep = 6;
constexpr float kMostReach = 1800;
constexpr float kAnyHeight = 1e5F;

}  // namespace

void LinkFinder::open(std::shared_ptr<const OpenPlace> place) {
    place_ = std::move(place);
    followed_.reset();
    found_.clear();
    problem_.clear();
    isSearching_ = false;
    reach_ = 0;
    ++search_;
    ++revision_;
}

void LinkFinder::follow(const LayerStream& layers) {
    const auto& chosen = layers.selected();
    if (followed_ == chosen) {
        return;
    }
    const stagekit::LayerShape* shape = chosen ? layers.find(*chosen) : nullptr;
    if (chosen && shape == nullptr) {
        return;
    }
    open(place_);
    followed_ = chosen;
    if (shape != nullptr && !shape->links.empty()) {
        search(*shape);
    }
}

void LinkFinder::search(const stagekit::LayerShape& shape) {
    Bounds around;
    for (const Vec3& point : shape.points) {
        around.add(point);
    }
    isSearching_ = true;
    read(around, {shape.links.begin(), shape.links.end()}, kFirstReach);
}

void LinkFinder::read(const Bounds& around, std::set<std::string> links, float reach) {
    errands_.later([this, place = place_, around, links = std::move(links), reach,
                    search = search_](const stagekit::IWorlds& worlds) -> Finish {
        const Bounds box{{around.low.x - reach, -kAnyHeight, around.low.z - reach},
                         {around.high.x + reach, kAnyHeight, around.high.z + reach}};
        Search out = searched(worlds, *place->world, box, links);
        return [this, around, links, reach, search, out = std::move(out)]() mutable {
            if (search != search_) {
                return;
            }
            std::erase_if(links, [&](const std::string& id) { return out.found.contains(id); });
            found_.merge(out.found);
            problem_ = std::move(out.problem);
            reach_ = reach;
            isSearching_ = problem_.empty() && !links.empty() && reach < kMostReach;
            ++revision_;
            if (isSearching_) {
                read(around, std::move(links), reach * kReachStep);
            }
        };
    });
}

LinkFinder::Search LinkFinder::searched(const stagekit::IWorlds& worlds, const WorldInfo& world,
                                        const Bounds& box, const std::set<std::string>& links) {
    Search out;
    try {
        for (std::size_t layer = 0; layer < world.layers.size() && out.found.size() < links.size();
             ++layer) {
            for (stagekit::LayerShape& shape : worlds.layers()->read(world.layers[layer].id, box)) {
                if (!shape.points.empty() && links.contains(shape.id)) {
                    const std::string id = shape.id;
                    out.found.try_emplace(id, Linked{layer, std::move(shape)});
                }
            }
        }
    } catch (const std::exception& error) {
        out.problem = error.what();
    }
    return out;
}

const LinkFinder::Linked* LinkFinder::find(const std::string& id) const {
    const auto found = found_.find(id);
    return found != found_.end() ? &found->second : nullptr;
}

}  // namespace stageforge
