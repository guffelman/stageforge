#pragma once

#include <optional>
#include <vector>

#include "editor/picker.hpp"
#include "editor/pointer_tool.hpp"
#include "editor/scene_view.hpp"

namespace stageforge {

struct Pointed {
    stagekit::Vec3 point;
    std::optional<ObjectId> object;
};

class PointTool final : public IPointerTool {
public:
    PointTool(const Scene& scene, const SceneView& view, const Picker& picker)
        : scene_(scene), view_(view), picker_(picker) {}

    void hover(const Pointer& pointer) override { hovered_ = find(pointer); }
    void press(const Pointer& pointer) override;
    void reset() override { hovered_.reset(); }
    [[nodiscard]] std::vector<Instance> instances() const override;

    [[nodiscard]] const std::optional<Pointed>& pointed() const { return pointed_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    [[nodiscard]] std::optional<Pointed> find(const Pointer& pointer) const;

    const Scene& scene_;
    const SceneView& view_;
    const Picker& picker_;
    std::optional<Pointed> hovered_;
    std::optional<Pointed> pointed_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
