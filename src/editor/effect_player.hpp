#pragma once

#include <map>
#include <memory>
#include <vector>

#include "editor/own_effects.hpp"
#include "editor/scene_view.hpp"
#include "scene/playing_effect.hpp"

namespace stageforge {

struct EffectSpot {
    unsigned number = 0;
    stagekit::Matrix place;
};

class EffectPlayer {
public:
    EffectPlayer(const Scene& scene, const SceneView& view, const OwnEffects& own)
        : scene_(scene), view_(view), own_(own) {}

    bool update(float seconds);
    [[nodiscard]] const std::vector<EffectInstance>& instances() const { return instances_; }

private:
    [[nodiscard]] std::shared_ptr<PlayingEffect> start(unsigned number) const;
    [[nodiscard]] std::vector<EffectSpot> spots() const;
    void place();

    const Scene& scene_;
    const SceneView& view_;
    const OwnEffects& own_;
    std::shared_ptr<const stagekit::EffectSet> effects_;
    std::map<unsigned, std::shared_ptr<PlayingEffect>> playing_;
    std::vector<EffectInstance> instances_;
    float owed_ = 0;
};

}  // namespace stageforge
