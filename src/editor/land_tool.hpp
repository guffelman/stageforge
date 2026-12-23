#pragma once

#include <optional>
#include <vector>

#include "assets/loader.hpp"
#include "editor/document.hpp"
#include "editor/pointer_tool.hpp"
#include "scene/land_brush.hpp"

namespace stageforge {

class LandTool final : public IPointerTool {
public:
    LandTool(Loader& loader, Document& document) : loader_(loader), document_(document) {}

    void hover(const Pointer& pointer) override;
    void press(const Pointer& pointer) override;
    void drag(const Pointer& pointer) override;
    void release() override;
    void reset() override;
    bool update(float seconds) override;

    void addLand();
    [[nodiscard]] Brush& brush() { return brush_; }
    [[nodiscard]] const Brush& brush() const { return brush_; }
    [[nodiscard]] bool hasLand() const;
    [[nodiscard]] bool dragging() const override { return stroke_.has_value(); }
    [[nodiscard]] std::vector<Instance> instances() const override;

private:
    struct Cursor {
        ObjectId land = 0;
        stagekit::Vec3 point;
    };
    struct Stroke {
        Brush brush;
        Cursor last;
        float level = 0;
    };

    [[nodiscard]] std::optional<Cursor> find(const Ray& ray) const;
    void work(float seconds);

    Loader& loader_;
    Document& document_;
    Brush brush_;
    std::optional<Cursor> cursor_;
    std::optional<Stroke> stroke_;
};

}  // namespace stageforge
