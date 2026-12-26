#include "editor/barrier_tool.hpp"

#include <algorithm>
#include <format>
#include <set>

#include "editor/gizmo.hpp"
#include "scene/level.hpp"
#include "stagekit/level/piece_file.hpp"
#include "stagekit/stage/barrier.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kStep = 80;
constexpr float kTolerance = 25;
constexpr float kCloses = 250;
constexpr float kBelowGround = 150;
constexpr Vec3 kPost{8, 100, 8};
constexpr std::array<float, 4> kPostTint{1, 0.25F, 0.22F, 1};

std::filesystem::path freeFile(const std::filesystem::path& folder) {
    for (int number = 1;; ++number) {
        const std::filesystem::path name =
            std::format("models/barrier_{}{}", number, level::kPieceExtension);
        if (!std::filesystem::exists(folder / name)) {
            return name;
        }
    }
}

}  // namespace

std::optional<BarrierTool::Spot> BarrierTool::find(const Pointer& pointer) const {
    std::set<ObjectId> standing;
    for (const auto& [id, object] : document_.scene().objects()) {
        if (object.isModel() && !object.land && !object.plan) {
            standing.insert(id);
        }
    }
    auto hit = picker_.ground(pointer.ray, standing);
    if (!hit) {
        hit = picker_.ground(pointer.ray);
    }
    if (!hit) {
        return std::nullopt;
    }
    return Spot{pointer.ray.at(hit->distance), hit->room};
}

void BarrierTool::hover(const Pointer& pointer) { cursor_ = find(pointer); }

void BarrierTool::press(const Pointer& pointer) {
    document_.requireOpen();
    hover(pointer);
    if (cursor_) {
        room_ = cursor_->room;
        line_ = {cursor_->point};
    }
}

void BarrierTool::drag(const Pointer& pointer) {
    hover(pointer);
    if (cursor_ && !line_.empty() && stagekit::length(cursor_->point - line_.back()) >= kStep) {
        line_.push_back(cursor_->point);
    }
}

void BarrierTool::release() {
    std::vector<Vec3> line = std::exchange(line_, {});
    if (line.size() < 2) {
        return;
    }
    if (line.size() > 3 && stagekit::length(line.back() - line.front()) < kCloses) {
        line.push_back(line.front());
    }
    build(stagekit::shapes::simplify(line, kTolerance));
}

void BarrierTool::build(std::vector<Vec3> line) {
    const stagekit::Matrix inside = view_.rooms().shift(room_).inverse();
    const Vec3 start = inside.point(line.front());
    for (Vec3& point : line) {
        point = inside.point(point) - start - Vec3{0, kBelowGround, 0};
    }
    const stagekit::Model model = stagekit::shapes::barrier(line, height_ + kBelowGround);
    const std::filesystem::path file = freeFile(document_.folder());
    std::filesystem::create_directories((document_.folder() / file).parent_path());
    stagekit::writeFile(document_.folder() / file, level::writePiece({model, {}}));
    Object barrier;
    barrier.tag = level::kModelList;
    barrier.name = "Invisible barrier";
    barrier.model = file.generic_string();
    barrier.use = ModelUse::Barrier;
    barrier.position = start;
    barrier.file = document_.roomFile(room_);
    document_.insert({std::move(barrier)});
}

void BarrierTool::reset() {
    cursor_.reset();
    line_.clear();
}

void BarrierTool::setHeight(float to) { height_ = std::clamp(to, kLowest, kHighest); }

std::vector<Instance> BarrierTool::instances() const {
    std::vector<Instance> out;
    const auto addPost = [&](const Vec3& point) {
        out.push_back(box(point + Vec3{0, kPost.y, 0}, kPost, kPostTint));
    };
    std::ranges::for_each(line_, addPost);
    if (cursor_) {
        addPost(cursor_->point);
    }
    return out;
}

}  // namespace stageforge
