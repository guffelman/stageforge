#pragma once

#include <optional>
#include <vector>

#include "editor/document.hpp"
#include "editor/drag.hpp"
#include "editor/scene_view.hpp"
#include "editor/selection.hpp"

namespace stageforge {

struct Pointer {
    Ray ray;
    bool snap = false;
};

class Handles {
public:
    Handles(Document& document, const SceneView& view, Selection& selection, const Camera& camera)
        : document_(document), view_(view), selection_(selection), camera_(camera) {}

    void setTool(Tool tool) { tool_ = tool; }
    void setSnapping(bool on) { snapping_ = on; }

    void hover(const Pointer& pointer);
    bool press(const Pointer& pointer);
    void drag(const Pointer& pointer);
    void release();
    void reset();

    [[nodiscard]] Tool tool() const { return tool_; }
    [[nodiscard]] bool snapping() const { return snapping_; }
    [[nodiscard]] bool dragging() const { return drag_.has_value(); }
    [[nodiscard]] std::vector<Instance> instances() const;

private:
    [[nodiscard]] std::optional<Gizmo> gizmo() const;

    Document& document_;
    const SceneView& view_;
    Selection& selection_;
    const Camera& camera_;
    Tool tool_ = Tool::Move;
    bool snapping_ = false;
    std::optional<Handle> hovered_;
    std::optional<Drag> drag_;
};

}  // namespace stageforge
