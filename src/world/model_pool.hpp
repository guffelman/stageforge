#pragma once

#include <cstddef>
#include <future>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

#include "assets/model_name.hpp"
#include "assets/sketch.hpp"
#include "stagekit/plugin/worlds.hpp"
#include "world/keep_order.hpp"

namespace stageforge {

void keepStep(stagekit::ModelAsset& model, float distance);

class ModelPool {
public:
    enum class State { Ready, Absent, Loading };
    struct Count {
        std::size_t loaded = 0;
        std::size_t missing = 0;
        std::string problem;
    };

    explicit ModelPool(std::size_t limit) : limit_(limit) {}

    [[nodiscard]] std::shared_ptr<const SketchModel> get(const stagekit::IWorlds& worlds,
                                                         const ModelStep& step);
    [[nodiscard]] State state(const ModelStep& step) const;
    [[nodiscard]] Count count() const;

private:
    using Loaded = std::shared_ptr<const SketchModel>;
    struct Slot {
        std::shared_future<Loaded> model;
        bool isReady = false;
    };

    [[nodiscard]] Loaded load(const stagekit::IWorlds& worlds, const ModelStep& step);

    std::size_t limit_;
    mutable std::mutex mutex_;
    std::unordered_map<ModelStep, Slot, ModelStepHash> slots_;
    KeepOrder<ModelStep> order_;
    Count count_;
};

}  // namespace stageforge
