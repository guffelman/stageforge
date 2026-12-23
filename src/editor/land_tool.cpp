#include "editor/land_tool.hpp"

#include <algorithm>
#include <cmath>
#include <memory>
#include <numbers>
#include <utility>

#include "assets/land_file.hpp"
#include "editor/gizmo.hpp"
#include "scene/hit.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kFirstTouch = 1.0F / 30;
constexpr float kDabsPerRadius = 4;
constexpr int kRingDots = 72;
constexpr float kDotSize = 0.012F;
constexpr std::array<float, 4> kRingTint{1, 1, 1, 1};

}  // namespace

bool LandTool::hasLand() const {
    return std::ranges::any_of(document_.scene().objects(),
                               [](const auto& entry) { return entry.second.land != nullptr; });
}

void LandTool::addLand() {
    if (!document_.isCustom()) {
        stagekit::fail("make a new stage first, then add land to it");
    }
    Object land = newLand();
    land.file = document_.roomFile(std::nullopt);
    for (const auto& [id, object] : document_.scene().objects()) {
        if (object.land) {
            land.position = object.position + Vec3{2 * Land::kHalfSize * object.scale.x, 0, 0};
        }
    }
    document_.insert({std::move(land)});
}

std::optional<LandTool::Cursor> LandTool::find(const Ray& ray) const {
    Nearest<Cursor> nearest;
    for (const auto& [id, object] : document_.scene().objects()) {
        if (!object.land || (stroke_ && stroke_->last.land != id)) {
            continue;
        }
        const stagekit::Matrix inverse = object.placement().matrix().inverse();
        const Ray local{inverse.point(ray.origin), inverse.direction(ray.direction)};
        if (const auto distance = object.land->hit(local)) {
            nearest.offer(distance, {id, local.origin + local.direction * *distance});
        }
    }
    return nearest.value;
}

void LandTool::hover(const Pointer& pointer) { cursor_ = find(pointer.ray); }

void LandTool::press(const Pointer& pointer) {
    hover(pointer);
    if (!cursor_) {
        return;
    }
    stroke_ = Stroke{brush_, *cursor_, cursor_->point.y};
    if (pointer.add) {
        stroke_->brush.kind = BrushKind::Smooth;
    }
    work(kFirstTouch);
}

void LandTool::drag(const Pointer& pointer) { hover(pointer); }

void LandTool::release() {
    stroke_.reset();
    document_.finishPreview();
}

void LandTool::reset() {
    cursor_.reset();
    if (stroke_) {
        release();
    }
}

bool LandTool::update(float seconds) {
    if (stroke_ && cursor_) {
        work(seconds);
    }
    return stroke_.has_value();
}

void LandTool::work(float seconds) {
    const Object* object = document_.scene().find(cursor_->land);
    if (object == nullptr) {
        return;
    }
    const Brush& brush = stroke_->brush;
    const Vec3 from = stroke_->last.point;
    const Vec3 way = cursor_->point - from;
    const int dabs = 1 + static_cast<int>(std::hypot(way.x, way.z) * kDabsPerRadius / brush.radius);
    Land land = *object->land;
    for (int dab = 1; dab <= dabs; ++dab) {
        const float along = static_cast<float>(dab) / static_cast<float>(dabs);
        apply(brush, {from + way * along, stroke_->level, seconds / static_cast<float>(dabs)},
              land);
    }
    stroke_->last = *cursor_;
    Object after = *object;
    after.land = std::make_shared<const Land>(std::move(land));
    document_.preview({after});
    loader_.draftModel(document_.folder(), after);
}

std::vector<Instance> LandTool::instances() const {
    const Object* object = cursor_ ? document_.scene().find(cursor_->land) : nullptr;
    if (object == nullptr || !object->land) {
        return {};
    }
    const stagekit::Matrix place = object->placement().matrix();
    const float half = brush_.radius * kDotSize;
    std::vector<Instance> out;
    for (int dot = 0; dot < kRingDots; ++dot) {
        const float angle = 2 * std::numbers::pi_v<float> * static_cast<float>(dot) / kRingDots;
        const float x = cursor_->point.x + std::cos(angle) * brush_.radius;
        const float z = cursor_->point.z + std::sin(angle) * brush_.radius;
        if (const auto height = object->land->height(x, z)) {
            out.push_back(box(place.point({x, *height, z}), {half, half, half}, kRingTint));
        }
    }
    return out;
}

}  // namespace stageforge
