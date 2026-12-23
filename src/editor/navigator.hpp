#pragma once

#include <optional>

#include "editor/scene_view.hpp"
#include "editor/selection.hpp"
#include "play/framework.hpp"
#include "scene/camera.hpp"

namespace stageforge {

class Navigator {
public:
    Navigator(const Scene& scene, SceneView& view, Selection& selection)
        : scene_(scene), view_(view), selection_(selection) {}

    void goToStart();
    void goToRoom(unsigned room);
    void showRoom(std::optional<unsigned> room);
    void showLayer(std::optional<unsigned> layer);
    void reveal(ObjectId id);
    void frameSelected();
    void setHour(float hour) { hour_ = hour; }

    [[nodiscard]] Camera& camera() { return camera_; }
    [[nodiscard]] float hour() const { return hour_; }
    [[nodiscard]] StartPoint startPoint() const;

private:
    void standAt(const Object& spawn);
    void deselectHidden();

    const Scene& scene_;
    SceneView& view_;
    Selection& selection_;
    Camera camera_;
    float hour_ = kNoon;
};

}  // namespace stageforge
