#pragma once

#include <optional>

#include "courage/level/exits.hpp"
#include "courage/stage/cutscene.hpp"
#include "editor/picker.hpp"
#include "editor/scene_view.hpp"
#include "editor/selection.hpp"
#include "play/start_point.hpp"
#include "project/project_views.hpp"
#include "scene/camera.hpp"
#include "scene/level.hpp"

namespace stageforge {

class Navigator {
public:
    Navigator(const Scene& scene, SceneView& view, const Picker& picker, Selection& selection)
        : scene_(scene), view_(view), picker_(picker), selection_(selection) {}

    void goToStart();
    void lookOver(const stagekit::Bounds& bounds);
    void goToArrival(const level::Arrival& arrival);
    void goToRoom(unsigned room);
    void goTo(const StageView& view);
    void look(const stagekit::CameraView& view);
    void showRoom(std::optional<unsigned> room);
    void showLayer(std::optional<unsigned> layer);
    void showSolids(bool on) { view_.showSolids(on); }
    void showProbes(bool on) { view_.showProbes(on); }
    void showPaths(bool on) { view_.showPaths(on); }
    void reveal(ObjectId id);
    void enterSelected();
    void frameSelected();
    void setHour(float hour) { hour_ = hour; }

    [[nodiscard]] Camera& camera() { return camera_; }
    [[nodiscard]] float hour() const { return hour_; }
    [[nodiscard]] stagekit::Matrix shift(unsigned room) const { return view_.rooms().shift(room); }
    [[nodiscard]] StageView stageView() const;
    [[nodiscard]] stagekit::CameraView seen() const;
    [[nodiscard]] StartPoint spotAhead() const;
    [[nodiscard]] StartPoint startPoint(const StageView& from) const;
    [[nodiscard]] StartPoint inFrontOf(const Object& object, const StageView& from) const;

private:
    [[nodiscard]] std::optional<StartPoint> standing(const Ray& ray,
                                                     const stagekit::Vec3& forward) const;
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
