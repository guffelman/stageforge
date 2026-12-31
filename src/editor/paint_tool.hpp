#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "assets/loader.hpp"
#include "assets/paint_base.hpp"
#include "editor/document.hpp"
#include "editor/pointer_tool.hpp"
#include "scene/paint_sheet.hpp"

namespace stageforge {

class PaintTool final : public IPointerTool {
public:
    static constexpr float kSmallest = 0.002F;
    static constexpr float kLargest = 0.5F;

    PaintTool(Loader& loader, Document& document) : loader_(loader), document_(document) {}

    void start();
    void stop();
    void show(const PaintOpened& opened);
    void hover(const Pointer& pointer) override;
    void press(const Pointer& pointer) override;
    void drag(const Pointer& pointer) override;
    void release() override;
    void reset() override;
    bool update(float seconds) override;

    void setBrush(const PaintBrush& brush);
    void resize(float by);
    void fill(std::size_t material);
    void clear();
    void setView(PaintView view);

    [[nodiscard]] const PaintBrush& brush() const { return brush_; }
    [[nodiscard]] PaintView view() const { return view_; }
    [[nodiscard]] const PaintSheet* sheet() const { return sheet_ ? &*sheet_ : nullptr; }
    [[nodiscard]] float size() const { return size_; }
    [[nodiscard]] const std::string& problem() const { return problem_; }
    [[nodiscard]] std::optional<std::uint32_t> group() const;
    [[nodiscard]] unsigned revision() const { return revision_; }
    [[nodiscard]] bool dragging() const override { return isPainting_; }
    [[nodiscard]] std::vector<Instance> instances() const override;

private:
    struct Wanted {
        GameFile file;
        ModelEdit edit;
        std::vector<stagekit::FileTime> times;
        bool operator==(const Wanted&) const = default;
    };

    [[nodiscard]] Wanted wanted() const;
    [[nodiscard]] bool isCurrent() const;
    void requireSheet() const;
    void follow();
    void open();
    void readPaint();
    void aim(const Pointer& pointer);
    void begin(const Pointer& pointer);
    void draw();
    void keep();
    void pick();

    Loader& loader_;
    Document& document_;
    PaintBrush brush_;
    PaintView view_ = PaintView::Model;
    Wanted asked_;
    std::shared_ptr<const PaintBase> base_;
    std::optional<PaintSheet> sheet_;
    SharedPaint shown_;
    std::optional<PaintHit> cursor_;
    std::optional<Ray> last_;
    std::string problem_;
    float size_ = 0;
    bool isOn_ = false;
    bool isPainting_ = false;
    bool hasTouched_ = false;
    unsigned revision_ = 0;
};

}  // namespace stageforge
