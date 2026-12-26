#include "editor/cast_preview.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <utility>

#include "editor/cutscene_editor.hpp"
#include "scene/level.hpp"
#include "stagekit/utility/angles.hpp"

namespace stageforge {

using stagekit::Move;
using stagekit::Vec3;

const Object* findCast(const Scene& scene, const stagekit::CastPart& part) {
    const auto objects = scene.objects() | std::views::values;
    const auto found = std::ranges::find_if(objects, [&](const Object& object) {
        return object.isActor() && object.name == part.actor && castHome(object) == part.home;
    });
    return found != objects.end() ? &*found : nullptr;
}

void CastPreview::begin(const stagekit::Shot& shot) {
    for (const stagekit::CastPart& part : shot.cast) {
        if (const Object* object = findCast(scene_, part)) {
            begin(part, *object);
        }
    }
    show();
}

void CastPreview::begin(const stagekit::CastPart& part, const Object& object) {
    const SceneView::StandIn placed{object.position, object.angle[1]};
    Role& role = roles_.try_emplace(object.id, Role{.seen = placed}).first->second;
    playUsual(role);
    const auto& [move, position, yaw] = part.act;
    role.goal.reset();
    role.pace = stagekit::paceOf(move);
    role.seen.hidden = move == Move::Hide;
    if (move == Move::Place) {
        role.seen.position = position;
        role.seen.heading = stagekit::toAngle(yaw);
    } else if (role.pace > 0) {
        role.goal = position;
        role.seen.heading = stagekit::headingOf(position - role.seen.position);
    }
    const ActorModel* model = models_.find(object);
    if (part.clip && model != nullptr && animations_.find(model->key) != nullptr) {
        role.playing = model->key;
        animations_.play(role.playing, {part.clip->archive, part.clip->file});
    }
}

void CastPreview::playUsual(Role& role) {
    const std::string key = std::exchange(role.playing, {});
    if (const Animations::Actor* actor = animations_.find(key)) {
        animations_.play(key, actor->defaultClip);
    }
}

void CastPreview::update(float seconds) {
    for (Role& role : roles_ | std::views::values) {
        if (!role.goal) {
            continue;
        }
        const Vec3 way = *role.goal - role.seen.position;
        const float left = std::hypot(way.x, way.z);
        const float step = role.pace * seconds;
        if (left <= step) {
            role.seen.position = *role.goal;
            role.goal.reset();
            playUsual(role);
        } else {
            role.seen.position = role.seen.position + way * (step / left);
        }
    }
    show();
}

void CastPreview::stop() {
    for (Role& role : roles_ | std::views::values) {
        playUsual(role);
    }
    roles_.clear();
    show();
}

void CastPreview::show() {
    std::map<ObjectId, SceneView::StandIn> seen;
    for (const auto& [id, role] : roles_) {
        seen[id] = role.seen;
    }
    view_.setStandIns(std::move(seen));
}

}  // namespace stageforge
