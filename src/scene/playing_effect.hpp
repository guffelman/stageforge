#pragma once

#include <memory>
#include <vector>

#include "stagekit/preview/emitter.hpp"

namespace stageforge {

struct EffectPart {
    std::vector<stagekit::Texture> textures;
    stagekit::Emitter emitter;
};

struct PlayingEffect {
    std::vector<EffectPart> parts;
};

struct EffectInstance {
    std::shared_ptr<const PlayingEffect> effect;
    stagekit::Matrix place;
};

}  // namespace stageforge
