#include "editor/cutscene_preview.hpp"

#include <algorithm>
#include <utility>

namespace stageforge {
namespace {

constexpr float kFadeSeconds = 0.5F;
constexpr float kLettersPerSecond = 18;

float holdSeconds(const stagekit::Shot& shot) {
    return std::max(shot.seconds, static_cast<float>(shot.text.size()) / kLettersPerSecond);
}

float lengthOf(const stagekit::Shot& shot) {
    return holdSeconds(shot) + (shot.fadeOut ? kFadeSeconds : 0);
}

stagekit::CameraView viewAt(const stagekit::Shot& shot, float passed) {
    if (!shot.to) {
        return shot.from;
    }
    const float way = std::min(passed / shot.seconds, 1.0F);
    const auto& [eye, target, fov] = shot.from;
    return {eye + (shot.to->eye - eye) * way, target + (shot.to->target - target) * way,
            fov + (shot.to->fov - fov) * way};
}

float darkAt(const stagekit::Shot& shot, float passed) {
    const float entering = shot.fadeIn ? 1 - passed / kFadeSeconds : 0;
    const float leaving = shot.fadeOut ? (passed - holdSeconds(shot)) / kFadeSeconds : 0;
    return std::clamp(std::max(entering, leaving), 0.0F, 1.0F);
}

}  // namespace

void CutscenePreview::play(stagekit::Cutscene scene) {
    stop();
    playing_ = {std::move(scene), navigator_.stageView(), navigator_.camera().lens()};
    cast_.begin(playing_->scene.shots.front());
}

void CutscenePreview::stop() {
    if (const auto ended = std::exchange(playing_, std::nullopt)) {
        navigator_.goTo(ended->before);
        navigator_.camera().setLens(ended->lens);
        cast_.stop();
    }
}

bool CutscenePreview::update(float seconds) {
    if (!playing_) {
        return false;
    }
    auto& [scene, before, lens, shot, passed] = *playing_;
    passed += seconds;
    if (const float length = lengthOf(scene.shots[shot]); passed >= length) {
        passed -= length;
        ++shot;
        if (shot < scene.shots.size()) {
            cast_.begin(scene.shots[shot]);
        }
    }
    if (shot == scene.shots.size()) {
        stop();
    } else {
        cast_.update(seconds);
        navigator_.look(viewAt(scene.shots[shot], passed));
    }
    return true;
}

std::optional<CutscenePreview::Shown> CutscenePreview::shown() const {
    if (!playing_) {
        return std::nullopt;
    }
    const stagekit::Shot& shot = playing_->scene.shots[playing_->shot];
    return Shown{playing_->scene.number, playing_->shot, shot.text, darkAt(shot, playing_->passed)};
}

}  // namespace stageforge
