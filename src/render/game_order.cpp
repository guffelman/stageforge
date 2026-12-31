#include "render/game_order.hpp"

#include <algorithm>
#include <iterator>
#include <tuple>

namespace stageforge {
namespace {

constexpr float kNearest = 1;
constexpr float kFarthest = 10000;
constexpr float kStep = (kFarthest - kNearest) / GameOrder::kActorSteps;

bool isSeenThrough(const Batch& batch, std::uint64_t visibleShapes) {
    const bool isHidden = batch.shape < kShapeBits && (visibleShapes >> batch.shape & 1U) == 0;
    return batch.translucent && batch.step == 0 && !isHidden;
}

}  // namespace

std::size_t GameOrder::stepOf(float away) {
    if (away <= kNearest + kStep) {
        return 0;
    }
    return away < kFarthest - kStep ? static_cast<std::size_t>(away / kStep) : kActorSteps - 1;
}

void GameOrder::addRoom(std::size_t draw, const std::vector<Batch>& batches,
                        std::uint64_t visibleShapes, std::uint32_t copies) {
    for (std::uint32_t copy = 0; copy < copies; ++copy) {
        for (std::uint32_t index = 0; index < batches.size(); ++index) {
            const Batch& batch = batches[index];
            if (isSeenThrough(batch, visibleShapes)) {
                entries_.push_back({batch.isDrawnLate ? List::LateRoom : List::Room,
                                    0,
                                    turns_ + batch.turn,
                                    {draw, index, copy}});
            }
        }
        turns_ += batches.size();
    }
}

void GameOrder::addActor(std::size_t draw, const std::vector<Batch>& batches,
                         std::uint64_t visibleShapes, std::span<const stagekit::Vec3> joints,
                         std::span<const Instance> instances) {
    const std::array<float, 4>& back = camera_.rows[2];
    for (std::uint32_t copy = 0; copy < instances.size(); ++copy) {
        const stagekit::Matrix place(instances[copy].place);
        for (std::uint32_t index = 0; index < batches.size(); ++index) {
            const Batch& batch = batches[index];
            if (!isSeenThrough(batch, visibleShapes)) {
                continue;
            }
            const stagekit::Vec3 joint =
                batch.joint < joints.size() ? joints[batch.joint] : stagekit::Vec3{};
            const float away =
                -stagekit::dot({back[0], back[1], back[2]}, place.point(joint) - camera_.eye);
            entries_.push_back(
                {List::Actor, stepOf(away), turns_ + batch.turn, {draw, index, copy}});
        }
        turns_ += batches.size();
    }
}

std::vector<LaterDraw> GameOrder::finish() {
    std::ranges::sort(entries_, [](const Entry& a, const Entry& b) {
        return std::tie(a.list, b.step, b.turn) < std::tie(b.list, a.step, a.turn);
    });
    std::vector<LaterDraw> out;
    out.reserve(entries_.size());
    std::ranges::transform(entries_, std::back_inserter(out), &Entry::what);
    return out;
}

}  // namespace stageforge
