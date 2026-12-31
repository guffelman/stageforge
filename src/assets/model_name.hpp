#pragma once

#include <compare>
#include <cstddef>
#include <functional>
#include <string>

namespace stageforge {

struct ModelName {
    std::string id;
    std::string variation;

    auto operator<=>(const ModelName&) const = default;
};

struct ModelNameHash {
    [[nodiscard]] std::size_t operator()(const ModelName& name) const {
        const std::hash<std::string> hash;
        return hash(name.id) * 31 + hash(name.variation);
    }
};

struct ModelStep {
    ModelName model;
    float distance = 0;

    auto operator<=>(const ModelStep&) const = default;
};

struct ModelStepHash {
    [[nodiscard]] std::size_t operator()(const ModelStep& step) const {
        return ModelNameHash()(step.model) * 31 + std::hash<float>()(step.distance);
    }
};

[[nodiscard]] inline std::string keyOf(const ModelName& name) {
    return name.variation.empty() ? name.id : name.id + '\n' + name.variation;
}

}  // namespace stageforge
