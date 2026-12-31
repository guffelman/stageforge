#include "scene/leaf_light.hpp"

#include <algorithm>
#include <cmath>

namespace stageforge {
namespace {

constexpr float kFrontLoss = 0.6F;
constexpr float kLeastThin = 1e-4F;

}  // namespace

LeafLight leafLight(float clear) {
    if (clear <= 0) {
        return {};
    }
    const float half = std::min(2 * clear, 1.0F);
    const float straight = std::clamp(2 * clear - 1, 0.0F, 1.0F);
    const float thin = std::fmax(0.2F * clear, kLeastThin);
    const float kept = std::exp2((half * half * 0.0914F - 0.0962F) / thin);
    const float passed = 0.25F * kept * (kept * kept + 3);
    return {1 - kFrontLoss * half, passed * (1 - 0.8283F * straight)};
}

}  // namespace stageforge
