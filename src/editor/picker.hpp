#pragma once

#include <optional>
#include <set>
#include <vector>

#include "editor/scene_view.hpp"
#include "scene/camera.hpp"

namespace stageforge {

class Picker {
public:
    enum class Water { Solid, Open };
    struct Hit {
        float distance = 0;
        unsigned room = 0;
        std::optional<ObjectId> model;
    };

    Picker(const Scene& scene, const SceneView& view) : scene_(scene), view_(view) {}

    [[nodiscard]] static Water waterUnder(const Object& object);
    [[nodiscard]] std::optional<Hit> ground(const Ray& ray, const std::set<ObjectId>& skipped = {},
                                            Water water = Water::Solid) const;
    [[nodiscard]] std::optional<ObjectId> pick(const Ray& ray) const;
    [[nodiscard]] std::vector<ObjectId> inside(const ScreenBox& area,
                                               const CameraView& camera) const;

private:
    [[nodiscard]] bool isSolidModel(const Object& object) const;
    [[nodiscard]] std::optional<ObjectId> pickArea(const Ray& ray, float reach) const;

    const Scene& scene_;
    const SceneView& view_;
};

}  // namespace stageforge
