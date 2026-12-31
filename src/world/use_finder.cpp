#include "world/use_finder.hpp"

#include <algorithm>
#include <exception>
#include <format>
#include <iostream>
#include <utility>

namespace stageforge {
namespace {

constexpr std::size_t kMostRegions = 40;
constexpr std::size_t kGrowth = 2;

void addUses(stagekit::Place read, RegionId region, const std::string& model,
             const stagekit::Vec3& from, std::vector<FoundUse>& found) {
    for (stagekit::PlacedObject& object : read.objects) {
        if (object.model == model) {
            found.push_back({region, std::move(object.id), object.position,
                             stagekit::length(object.position - from)});
        }
    }
}

}  // namespace

void UseFinder::open(std::shared_ptr<const OpenPlace> place) {
    close();
    place_ = std::move(place);
}

void UseFinder::close() {
    place_.reset();
    running_ = false;
    stop();
}

void UseFinder::stop() {
    model_.clear();
    nearest_.clear();
    regions_ = 0;
    index_.stop();
    ++revision_;
}

void UseFinder::look(const std::string& model, const stagekit::Vec3& from) {
    model_ = model;
    from_ = from;
    nearest_.clear();
    regions_ = 0;
    ++revision_;
    index_.start();
}

std::size_t UseFinder::count() const {
    const ModelUses* uses = index_.find(model_);
    return uses != nullptr ? uses->count : 0;
}

void UseFinder::update() {
    if (model_.empty() || running_ || place_ == nullptr) {
        return;
    }
    const ModelUses* uses = index_.find(model_);
    if (uses == nullptr || uses->regions.size() == regions_) {
        return;
    }
    const bool isDone = index_.state() == UsageIndex::State::Ready;
    if (isDone || regions_ == 0 || uses->regions.size() >= regions_ * kGrowth) {
        read(*uses);
    }
}

void UseFinder::read(const ModelUses& uses) {
    regions_ = uses.regions.size();
    std::vector<std::pair<float, RegionId>> order;
    order.reserve(uses.regions.size());
    for (const RegionId region : uses.regions) {
        const stagekit::Vec3 middle = place_->world->regions.at(region).seenFrom.center();
        order.emplace_back(stagekit::length(middle - from_), region);
    }
    const auto last =
        order.begin() + static_cast<std::ptrdiff_t>(std::min(order.size(), kMostRegions));
    std::ranges::partial_sort(order, last);
    order.erase(last, order.end());
    running_ = true;
    errands_.later([this, place = place_, model = model_, from = from_,
                    order = std::move(order)](const stagekit::IWorlds& worlds) -> Finish {
        std::vector<FoundUse> found;
        for (const auto& [distance, region] : order) {
            const std::string& id = place->world->regions.at(region).id;
            try {
                addUses(worlds.read(id), region, model, from, found);
            } catch (const std::exception& error) {
                std::cerr << std::format("{} could not be searched: {}\n", id, error.what());
            }
        }
        std::ranges::sort(found, {}, &FoundUse::distance);
        found.resize(std::min(found.size(), kMostShown));
        return [this, model, found = std::move(found)]() mutable {
            running_ = false;
            if (model == model_) {
                nearest_ = std::move(found);
                ++revision_;
            }
        };
    });
}

}  // namespace stageforge
