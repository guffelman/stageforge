#pragma once

#include <optional>
#include <set>
#include <vector>

#include "editor/scene_view.hpp"
#include "editor/world_objects.hpp"
#include "scene/camera.hpp"

namespace stageforge {

class Picker {
public:
    enum class Layer { Everything, Floor, DryFloor };
    struct Hit {
        float distance = 0;
        unsigned room = 0;
        std::optional<ObjectId> model;
        std::optional<StockRef> stock;
    };

    Picker(const Scene& scene, const SceneView& view, WorldObjects* world = nullptr)
        : scene_(scene), view_(view), world_(world) {}

    [[nodiscard]] static Layer floorFor(const Object& object);
    [[nodiscard]] std::optional<Hit> ground(const Ray& ray, const std::set<ObjectId>& skipped = {},
                                            Layer layer = Layer::Floor) const;
    [[nodiscard]] std::optional<ObjectId> pick(const Ray& ray) const;
    [[nodiscard]] std::vector<ObjectId> inside(const ScreenBox& area,
                                               const CameraView& camera) const;

private:
    [[nodiscard]] bool isShownModel(const Object& object) const;
    [[nodiscard]] std::optional<ObjectId> pickArea(const Ray& ray, float reach) const;

    const Scene& scene_;
    const SceneView& view_;
    WorldObjects* world_;
};

}  // namespace stageforge
