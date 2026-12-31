#pragma once

#include <optional>
#include <variant>
#include <vector>

#include "editor/box_select.hpp"
#include "editor/document.hpp"
#include "editor/drag.hpp"
#include "editor/picker.hpp"
#include "editor/pointer_tool.hpp"
#include "editor/scene_view.hpp"
#include "editor/selection.hpp"
#include "editor/world_objects.hpp"
#include "world/layer_stream.hpp"

namespace stageforge {

class Handles final : public IPointerTool {
public:
    Handles(Document& document, WorldObjects& world, const SceneView& view, const Picker& picker,
            Selection& selection, const Camera& camera, LayerStream& layers)
        : document_(document),
          world_(world),
          view_(view),
          picker_(picker),
          selection_(selection),
          camera_(camera),
          layers_(layers) {}

    void setTool(Tool tool) { tool_ = tool; }
    void setSnapping(bool on) { snapping_ = on; }
    void pickWhole(bool on) { picksWhole_ = on; }

    void hover(const Pointer& pointer) override;
    void press(const Pointer& pointer) override;
    void drag(const Pointer& pointer) override;
    void release() override;
    void reset() override;

    [[nodiscard]] Tool tool() const { return tool_; }
    [[nodiscard]] bool snapping() const { return snapping_; }
    [[nodiscard]] bool picksWhole() const { return picksWhole_; }
    [[nodiscard]] bool dragging() const override { return gesture_.index() != 0; }
    [[nodiscard]] std::optional<ScreenBox> box() const;
    [[nodiscard]] std::vector<Instance> instances() const override;

private:
    [[nodiscard]] std::optional<Gizmo> gizmo() const;
    void pick(const Pointer& pointer);
    [[nodiscard]] bool pickLayer(const Pointer& pointer);
    [[nodiscard]] std::vector<Object> grabbed() const;
    void preview(std::vector<Object> objects, bool fits);
    void moveObjects(const Drag& drag, const Pointer& pointer);

    Document& document_;
    WorldObjects& world_;
    const SceneView& view_;
    const Picker& picker_;
    Selection& selection_;
    const Camera& camera_;
    LayerStream& layers_;
    Tool tool_ = Tool::Move;
    bool snapping_ = false;
    bool picksWhole_ = true;
    std::optional<Handle> hovered_;
    std::variant<std::monostate, Drag, BoxSelect> gesture_;
};

}  // namespace stageforge
