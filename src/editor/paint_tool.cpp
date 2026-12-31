#include "editor/paint_tool.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

#include "editor/gizmo.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kFirstRadius = 0.05F;
constexpr float kStepsPerRadius = 3;
constexpr int kMostSteps = 24;
constexpr int kRingDots = 48;
constexpr float kDotSize = 0.025F;
constexpr float kLift = 0.02F;
constexpr std::array<float, 4> kRingTint{1, 1, 1, 1};

Ray between(const Ray& from, const Ray& to, float share) {
    return {from.origin + (to.origin - from.origin) * share,
            stagekit::normalized(from.direction + (to.direction - from.direction) * share)};
}

bool isSame(const SharedPaint& a, const SharedPaint& b) {
    return a == b || (a != nullptr && b != nullptr && *a == *b);
}

}  // namespace

void PaintTool::start() {
    const ModelDetails* details = document_.models().details();
    if (details == nullptr) {
        stagekit::fail("open a model first");
    }
    if (isPicture(details->file)) {
        stagekit::fail("a picture has no corners to paint");
    }
    isOn_ = true;
    size_ = 0;
    open();
}

void PaintTool::stop() {
    isOn_ = false;
    reset();
    sheet_.reset();
    base_ = nullptr;
    shown_ = nullptr;
    problem_.clear();
    ++revision_;
}

PaintTool::Wanted PaintTool::wanted() const {
    const ModelEditor& models = document_.models();
    Wanted out{models.details()->file, models.current(), {}};
    out.edit.paint = nullptr;
    out.times = fileTimes(models.root(), out.edit);
    return out;
}

void PaintTool::open() {
    asked_ = wanted();
    base_ = nullptr;
    shown_ = nullptr;
    sheet_.reset();
    cursor_.reset();
    problem_.clear();
    isPainting_ = false;
    hasTouched_ = false;
    ++revision_;
    loader_.openPaint(asked_.file, asked_.edit, document_.models().root());
}

void PaintTool::show(const PaintOpened& opened) {
    if (!isOn_) {
        return;
    }
    const auto& base = opened.base;
    const bool isAsked =
        base == nullptr ? !sheet_ : Wanted{base->file, base->edit, base->times} == asked_;
    if (!isAsked) {
        return;
    }
    ++revision_;
    if (base == nullptr || !base->problem.empty()) {
        problem_ = base == nullptr ? opened.problem : base->problem;
        return;
    }
    base_ = base;
    const bool isNew = size_ == 0;
    stagekit::Bounds bounds;
    std::ranges::for_each(base_->source.points, [&](const Vec3& point) { bounds.add(point); });
    size_ = stagekit::length(bounds.size());
    if (isNew) {
        brush_.radius = size_ * kFirstRadius;
    }
    readPaint();
}

void PaintTool::readPaint() {
    shown_ = document_.models().current().paint;
    sheet_.emplace(base_->source);
    problem_.clear();
    cursor_.reset();
    if (shown_ != nullptr) {
        try {
            sheet_->load(*shown_);
        } catch (const stagekit::Error& error) {
            problem_ = error.what();
            sheet_.emplace(base_->source);
        }
    }
    draw();
    ++revision_;
}

bool PaintTool::isCurrent() const {
    const ModelEditor& models = document_.models();
    return models.details() != nullptr && wanted() == asked_ &&
           isSame(shown_, models.current().paint);
}

void PaintTool::requireSheet() const {
    if (!sheet_) {
        stagekit::fail("{}", problem_.empty() ? "the model is still being opened" : problem_);
    }
    if (!problem_.empty()) {
        stagekit::fail("take the old paint off first, it does not fit this shape");
    }
}

void PaintTool::follow() {
    if (!isOn_ || isPainting_ || document_.models().details() == nullptr) {
        return;
    }
    if (!(wanted() == asked_)) {
        open();
    } else if (base_ != nullptr && !isSame(shown_, document_.models().current().paint)) {
        readPaint();
    }
}

bool PaintTool::update(float) {
    follow();
    return isPainting_;
}

void PaintTool::aim(const Pointer& pointer) {
    cursor_ = sheet_ ? sheet_->shape().hit(pointer.ray) : std::nullopt;
}

void PaintTool::hover(const Pointer& pointer) {
    const auto before = group();
    aim(pointer);
    if (group() != before) {
        ++revision_;
    }
}

void PaintTool::press(const Pointer& pointer) {
    follow();
    aim(pointer);
    const bool isPick = brush_.action == PaintAction::Pick || pointer.snap;
    const bool isStroke = !isPick && brush_.action != PaintAction::Fill;
    if (!cursor_) {
        isPainting_ = isStroke && sheet_ && problem_.empty();
        return;
    }
    requireSheet();
    if (isStroke) {
        isPainting_ = true;
        begin(pointer);
    } else if (isPick) {
        pick();
    } else {
        fill(sheet_->shape().group(cursor_->triangle));
    }
}

void PaintTool::begin(const Pointer& pointer) {
    PaintBrush brush = brush_;
    if (pointer.add) {
        brush.action = PaintAction::Erase;
    }
    document_.startStep();
    hasTouched_ = true;
    last_ = pointer.ray;
    sheet_->begin(brush, *cursor_);
    draw();
}

void PaintTool::drag(const Pointer& pointer) {
    const std::optional<PaintHit> before = cursor_;
    aim(pointer);
    if (!hasTouched_) {
        if (cursor_) {
            begin(pointer);
        }
        return;
    }
    if (cursor_ && before) {
        const float away = stagekit::length(cursor_->point - before->point);
        const int steps =
            std::clamp(static_cast<int>(away * kStepsPerRadius / brush_.radius), 1, kMostSteps);
        for (int step = 1; step < steps; ++step) {
            const float share = static_cast<float>(step) / static_cast<float>(steps);
            if (const auto hit = sheet_->shape().hit(between(*last_, pointer.ray, share))) {
                sheet_->dab(*hit);
            }
        }
    }
    last_ = pointer.ray;
    if (cursor_) {
        sheet_->dab(*cursor_);
        draw();
    }
}

void PaintTool::release() {
    isPainting_ = false;
    if (std::exchange(hasTouched_, false) && isCurrent()) {
        keep();
    }
}

void PaintTool::reset() {
    release();
    cursor_.reset();
}

void PaintTool::draw() {
    if (sheet_ && base_ != nullptr) {
        loader_.draftPaint(base_, std::make_shared<const ModelPaint>(sheet_->paint()), view_);
    }
}

void PaintTool::keep() {
    ModelPaint paint = sheet_->paint();
    SharedPaint next =
        paint.corners.empty() ? nullptr : std::make_shared<const ModelPaint>(std::move(paint));
    if (isSame(next, shown_)) {
        return;
    }
    shown_ = std::move(next);
    document_.models().setPaint(shown_);
    ++revision_;
}

void PaintTool::pick() {
    const stagekit::Color found = sheet_->colorAt(*cursor_);
    for (std::size_t channel = 0; channel < found.size(); ++channel) {
        const std::uint8_t part = channel == kAlphaChannel ? kPaintsAlpha : kPaintsColor;
        if ((brush_.parts & part) != 0) {
            brush_.color[channel] = found[channel];
        }
    }
    if (brush_.action == PaintAction::Pick) {
        brush_.action = PaintAction::Paint;
    }
    ++revision_;
}

void PaintTool::setBrush(const PaintBrush& brush) {
    brush_ = brush;
    brush_.radius = std::clamp(brush.radius, size_ * kSmallest, size_ * kLargest);
    brush_.strength = std::clamp(brush.strength, 0.0F, 1.0F);
    brush_.softness = std::clamp(brush.softness, 0.0F, 1.0F);
    ++revision_;
}

void PaintTool::resize(float by) {
    PaintBrush brush = brush_;
    brush.radius *= by;
    setBrush(brush);
}

void PaintTool::fill(std::size_t material) {
    follow();
    requireSheet();
    if (material >= sheet_->groups().size()) {
        stagekit::fail("the model has no material {}", material);
    }
    const PaintGroup& group = sheet_->groups()[material];
    if ((group.takes & brush_.parts) == 0) {
        stagekit::fail("{} cannot be painted this way. {}", group.name, group.note);
    }
    document_.startStep();
    sheet_->fill(brush_, static_cast<std::uint32_t>(material));
    draw();
    keep();
}

void PaintTool::clear() {
    document_.startStep();
    document_.models().setPaint(nullptr);
}

void PaintTool::setView(PaintView view) {
    view_ = view;
    draw();
    ++revision_;
}

std::optional<std::uint32_t> PaintTool::group() const {
    if (!cursor_ || !sheet_) {
        return std::nullopt;
    }
    return sheet_->shape().group(cursor_->triangle);
}

std::vector<Instance> PaintTool::instances() const {
    if (!cursor_) {
        return {};
    }
    const Vec3& up = cursor_->normal;
    const Vec3 other = std::abs(up.y) < 0.9F ? Vec3{0, 1, 0} : Vec3{1, 0, 0};
    const Vec3 side = stagekit::normalized(stagekit::cross(up, other));
    const Vec3 ahead = stagekit::cross(up, side);
    const Vec3 center = cursor_->point + up * (brush_.radius * kLift);
    const float half = brush_.radius * kDotSize;
    std::vector<Instance> out;
    for (int dot = 0; dot < kRingDots; ++dot) {
        const float angle = 2 * std::numbers::pi_v<float> * static_cast<float>(dot) / kRingDots;
        const Vec3 away = side * std::cos(angle) + ahead * std::sin(angle);
        out.push_back(box(center + away * brush_.radius, {half, half, half}, kRingTint));
    }
    return out;
}

}  // namespace stageforge
