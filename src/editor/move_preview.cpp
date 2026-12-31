#include "editor/move_preview.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

#include "courage/level/angles.hpp"
#include "stagekit/formats/animation.hpp"
#include "stagekit/link/live_game.hpp"

namespace stageforge {
namespace {

using stagekit::Matrix;
using stagekit::Placement;
using stagekit::Vec3;

struct Edge {
    std::size_t joint = 0;
    Vec3 grip;
    Vec3 tip;
};

std::vector<Edge> edgesOf(const stagekit::Creature& creature) {
    std::vector<Edge> out;
    for (const auto& [joint, points] : creature.edges()) {
        const auto [grip, tip] = std::ranges::minmax(points, {}, stagekit::length);
        out.push_back({joint, grip, tip});
    }
    return out;
}

bool isSame(const Placement& one, const Placement& other) {
    return one.position == other.position && one.degrees == other.degrees &&
           one.scale == other.scale;
}

}  // namespace

const std::vector<float>* MovePreview::motion() const {
    if (table_.creature() == nullptr) {
        return nullptr;
    }
    const auto& motions = table_.creature()->motions;
    const auto found = motions.find(stagekit::plainName(move_));
    return found == motions.end() ? nullptr : &found->second;
}

void MovePreview::choose(const std::string& move) {
    if (move != move_) {
        move_ = move;
        frame_ = 0;
        follow();
    }
}

void MovePreview::follow() {
    followed_ = table_.revision();
    ++revision_;
    blades_.clear();
    const Object* const object = table_.object();
    if (const std::vector<float>* const moving = motion(); moving != nullptr && object != nullptr) {
        blades_ = level::followBlades(*table_.creature(), *moving, object->scale.y);
        frame_ = std::min(frame_, static_cast<float>(blades_.size() - 1));
    }
}

void MovePreview::seek(float share) {
    isPlaying_ = false;
    if (!blades_.empty()) {
        frame_ = std::round(std::clamp(share, 0.0F, 1.0F) * static_cast<float>(blades_.size() - 1));
    }
}

void MovePreview::stop() {
    move_.clear();
    ++revision_;
    blades_.clear();
    isPlaying_ = false;
    if (shown_) {
        view_.stopPose(shown_->id);
        view_.setTrail({});
        shown_.reset();
    }
}

bool MovePreview::update(float seconds) {
    if (move_.empty()) {
        return false;
    }
    if (followed_ != table_.revision()) {
        follow();
    }
    const Object* const object = table_.object();
    if (object == nullptr || blades_.empty() || !view_.hasModel(table_.key())) {
        return false;
    }
    if (isPlaying_) {
        frame_ = std::fmod(frame_ + seconds * stagekit::kFramesPerSecond,
                           static_cast<float>(blades_.size()));
    }
    const Placement place{object->position, {0, yawDegrees(*object), 0}, object->scale};
    const bool isMoved = !shown_ || shown_->id != object->id || !isSame(shown_->place, place);
    const bool isNew = isMoved || shown_->table != followed_;
    if (!isNew && shown_->frame == frame()) {
        return isPlaying_;
    }
    if (shown_ && shown_->id != object->id) {
        view_.stopPose(shown_->id);
    }
    pose(*object, place);
    drawTrail(*object, place);
    shown_ = {object->id, frame(), followed_, place};
    return true;
}

void MovePreview::pose(const Object& object, const Placement& place) {
    const Matrix turn = Placement{{}, place.degrees, place.scale}.matrix();
    std::vector<Matrix> bones = table_.creature()->jointsAt(*motion(), frame());
    for (Matrix& bone : bones) {
        bone = turn * bone;
    }
    auto pose = std::make_shared<stagekit::LivePose>();
    pose->models.push_back({.archive = {},
                            .origin = place.position,
                            .entry = 0,
                            .visibleShapes = std::numeric_limits<std::uint64_t>::max(),
                            .bones = std::move(bones)});
    view_.setPose(object.id, {std::move(pose), {table_.key()}});
}

void MovePreview::drawTrail(const Object& object, const Placement& place) {
    const stagekit::CreatureMoves& moves = table_.moves();
    const auto move = std::ranges::find(moves.moves, move_, &stagekit::CreatureMove::name);
    const auto last = static_cast<float>(blades_.size() - 1);
    const auto hits = [&](std::size_t at) {
        return move != moves.moves.end() &&
               std::ranges::any_of(move->swings, [&](const stagekit::Swing& swing) {
                   const float share = static_cast<float>(at) / last;
                   return swing.usesBlade && share >= swing.from && share <= swing.to;
               });
    };
    const std::vector<Edge> edges = edgesOf(*table_.creature());
    const Matrix world = place.matrix();
    SceneView::Trail trail{object.id, {}};
    std::vector<Vec3> before;
    for (std::size_t at = 0; at < blades_.size(); ++at) {
        const std::vector<Matrix> joints = table_.creature()->jointsAt(*motion(), at);
        std::vector<Vec3> tips;
        for (const auto& [joint, grip, tip] : edges) {
            const Matrix held = world * joints[joint];
            const Vec3 end = tips.emplace_back(held.point(tip));
            const bool isHit = hits(at);
            if (!before.empty()) {
                trail.lines.push_back({before[tips.size() - 1], end, isHit});
            }
            if (isHit) {
                trail.lines.push_back({held.point(grip), end, true});
            }
        }
        before = std::move(tips);
    }
    view_.setTrail(std::move(trail));
}

}  // namespace stageforge
