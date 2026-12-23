#pragma once

#include "editor/gizmo.hpp"
#include "scene/scene.hpp"

namespace stageforge {

inline constexpr float kMaxModelScale = 1000;

class Drag {
public:
    Drag(const Gizmo& gizmo, Handle handle, Object start, const Ray& ray);

    [[nodiscard]] const Object& start() const { return start_; }
    [[nodiscard]] bool followsGround() const {
        return gizmo_.tool == Tool::Move && handle_ == Handle::Center;
    }
    [[nodiscard]] Handle handle() const { return handle_; }
    [[nodiscard]] Object apply(const Ray& ray, bool snapping) const;

private:
    [[nodiscard]] Object moved(const Ray& ray, bool snapping) const;
    [[nodiscard]] Object turned(const Ray& ray, bool snapping) const;
    [[nodiscard]] Object scaled(const Ray& ray, bool snapping) const;
    [[nodiscard]] float along(const Ray& ray) const;

    Gizmo gizmo_;
    Handle handle_;
    Object start_;
    float grab_;
};

}  // namespace stageforge
