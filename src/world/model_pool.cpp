#include "world/model_pool.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <exception>
#include <format>
#include <map>
#include <vector>

#include "assets/prop_mesh.hpp"
#include "scene/place.hpp"

namespace stageforge {
namespace {

using Clock = std::chrono::steady_clock;

constexpr std::size_t kSlotBytes = 256;

}  // namespace

void keepStep(stagekit::ModelAsset& model, float distance) {
    std::map<int, float> reaches;
    for (const stagekit::AssetPart& part : model.parts) {
        if (part.drawn) {
            float& reach = reaches[part.level];
            reach = std::fmax(reach, part.distance.value_or(kFarthest));
        }
    }
    if (reaches.empty()) {
        return;
    }
    const auto found =
        std::ranges::find_if(reaches, [&](const auto& step) { return distance < step.second; });
    const int level = found != reaches.end() ? found->first : reaches.rbegin()->first;
    std::erase_if(model.parts, [&](const stagekit::AssetPart& part) {
        return part.drawn && part.level != level;
    });
}

std::shared_ptr<const SketchModel> ModelPool::get(const stagekit::IWorlds& worlds,
                                                  const ModelStep& step) {
    std::promise<Loaded> promise;
    std::shared_future<Loaded> known;
    {
        const std::scoped_lock lock(mutex_);
        const auto [found, isNew] = slots_.try_emplace(step);
        if (isNew) {
            found->second.model = promise.get_future().share();
        } else {
            known = found->second.model;
            order_.use(step);
        }
    }
    if (known.valid()) {
        return known.get();
    }
    const Clock::time_point began = Clock::now();
    Loaded loaded = load(worlds, step);
    const double seconds = std::chrono::duration<double>(Clock::now() - began).count();
    promise.set_value(loaded);
    const std::scoped_lock lock(mutex_);
    slots_.at(step).isReady = true;
    order_.keep(step, {.seconds = seconds, .bytes = kSlotBytes + (loaded ? loaded->bytes() : 0)});
    while (order_.bytes() > limit_) {
        slots_.erase(*order_.takeLeast());
    }
    return loaded;
}

ModelPool::Loaded ModelPool::load(const stagekit::IWorlds& worlds, const ModelStep& step) {
    const auto& [model, distance] = step;
    try {
        stagekit::ModelAsset shape = worlds.shape(model.id, model.variation);
        keepStep(shape, distance);
        auto out = std::make_shared<const SketchModel>(propData(model.id, shape));
        const std::scoped_lock lock(mutex_);
        ++count_.loaded;
        return out;
    } catch (const std::exception& error) {
        const std::scoped_lock lock(mutex_);
        if (count_.missing++ == 0) {
            count_.problem = std::format("{}: {}", model.id, error.what());
        }
        return nullptr;
    }
}

ModelPool::State ModelPool::state(const ModelStep& step) const {
    const std::scoped_lock lock(mutex_);
    const auto found = slots_.find(step);
    if (found == slots_.end()) {
        return State::Absent;
    }
    return found->second.isReady ? State::Ready : State::Loading;
}

ModelPool::Count ModelPool::count() const {
    const std::scoped_lock lock(mutex_);
    return count_;
}

}  // namespace stageforge
