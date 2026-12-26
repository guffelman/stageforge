#pragma once

#include <vector>

#include "editor/document.hpp"
#include "editor/picker.hpp"
#include "editor/pointer_tool.hpp"
#include "editor/scene_view.hpp"

namespace stageforge {

class BarrierTool final : public IPointerTool {
public:
    static constexpr float kLowest = 200;
    static constexpr float kHighest = 3000;

    BarrierTool(Document& document, const SceneView& view, const Picker& picker)
        : document_(document), view_(view), picker_(picker) {}

    void hover(const Pointer& pointer) override;
    void press(const Pointer& pointer) override;
    void drag(const Pointer& pointer) override;
    void release() override;
    void reset() override;
    [[nodiscard]] bool dragging() const override { return !line_.empty(); }
    [[nodiscard]] std::vector<Instance> instances() const override;

    void setHeight(float to);
    [[nodiscard]] float height() const { return height_; }

private:
    struct Spot {
        stagekit::Vec3 point;
        unsigned room = 0;
    };

    [[nodiscard]] std::optional<Spot> find(const Pointer& pointer) const;
    void build(std::vector<stagekit::Vec3> line);

    Document& document_;
    const SceneView& view_;
    const Picker& picker_;
    std::optional<Spot> cursor_;
    std::vector<stagekit::Vec3> line_;
    unsigned room_ = 0;
    float height_ = 1000;
};

}  // namespace stageforge
