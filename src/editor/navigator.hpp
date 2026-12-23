#pragma once

#include <optional>

#include "editor/picker.hpp"
#include "editor/scene_view.hpp"
#include "editor/selection.hpp"
#include "play/framework.hpp"
#include "scene/camera.hpp"
#include "scene/exits.hpp"

namespace stageforge {

class Navigator {
public:
    Navigator(const Scene& scene, SceneView& view, const Picker& picker, Selection& selection)
        : scene_(scene), view_(view), picker_(picker), selection_(selection) {}

    void goToStart();
    void goToArrival(const Arrival& arrival);
    void goToRoom(unsigned room);
    void showRoom(std::optional<unsigned> room);
    void showLayer(std::optional<unsigned> layer);
    void showSolids(bool on) { view_.showSolids(on); }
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
    const Picker& picker_;
    Selection& selection_;
    Camera camera_;
    float hour_ = kNoon;
};

}  // namespace stageforge
