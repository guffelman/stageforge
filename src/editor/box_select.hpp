#pragma once

#include <optional>

#include "editor/picker.hpp"
#include "editor/pointer_tool.hpp"
#include "editor/selection.hpp"

namespace stageforge {

class BoxSelect {
public:
    explicit BoxSelect(const Pointer& start) : start_(start) {}

    void stretch(const Pointer& pointer);
    void apply(const Picker& picker, const Camera& camera, Selection& selection) const;

    [[nodiscard]] const std::optional<ScreenBox>& area() const { return area_; }

private:
    Pointer start_;
    std::optional<ScreenBox> area_;
};

}  // namespace stageforge
