#include "editor/box_select.hpp"

#include <cmath>

namespace stageforge {
namespace {

constexpr float kSmallest = 0.015F;

}  // namespace

void BoxSelect::stretch(const Pointer& pointer) {
    const auto [startX, startY] = start_.point;
    const auto [x, y] = pointer.point;
    const ScreenBox area{{std::fmin(startX, x), std::fmin(startY, y)},
                         {std::fmax(startX, x), std::fmax(startY, y)}};
    if (area_ || std::fmax(area.high.x - area.low.x, area.high.y - area.low.y) > kSmallest) {
        area_ = area;
    }
}

void BoxSelect::apply(const Picker& picker, const Camera& camera, Selection& selection) const {
    if (!area_) {
        return;
    }
    if (!start_.add) {
        selection.clear();
    }
    selection.add(picker.inside(*area_, camera.view(start_.aspect)));
}

}  // namespace stageforge
