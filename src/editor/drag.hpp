#pragma once

#include <vector>

#include "editor/gizmo.hpp"
#include "scene/level.hpp"

namespace stageforge {

class Drag {
public:
    Drag(const Gizmo& gizmo, Handle handle, std::vector<Object> start, const Ray& ray);

    [[nodiscard]] const Object& first() const { return start_.front(); }
    [[nodiscard]] bool followsGround() const {
        return gizmo_.tool == Tool::Move && handle_ == Handle::Center;
    }
    [[nodiscard]] Handle handle() const { return handle_; }
    [[nodiscard]] std::vector<Object> apply(const Ray& ray, bool snapping) const;
    [[nodiscard]] std::vector<Object> shifted(const stagekit::Vec3& by) const;

private:
    [[nodiscard]] std::vector<Object> moved(const Ray& ray, bool snapping) const;
    [[nodiscard]] std::vector<Object> turned(const Ray& ray, bool snapping) const;
    [[nodiscard]] std::vector<Object> scaled(const Ray& ray, bool snapping) const;
    [[nodiscard]] Object resized(Object object, float ratio, bool snapping) const;
    [[nodiscard]] bool isGroup() const { return start_.size() > 1; }
    [[nodiscard]] float along(const Ray& ray) const;

    Gizmo gizmo_;
    Handle handle_;
    std::vector<Object> start_;
    float grab_;
};

}  // namespace stageforge
