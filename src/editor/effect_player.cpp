#include "editor/effect_player.hpp"

#include <cmath>

#include "stagekit/stage/torches.hpp"

namespace stageforge {
namespace {

constexpr float kStepsPerSecond = 30;
constexpr int kWarmUp = 45;

void step(PlayingEffect& effect, int steps) {
    for (EffectPart& part : effect.parts) {
        for (int index = 0; index < steps; ++index) {
            part.emitter.step();
        }
    }
}

stagekit::Matrix placeOf(const Object& object) {
    stagekit::Placement out = object.placement();
    const float size = stagekit::effectSize(object.params);
    out.scale = {size, size, size};
    return out.matrix();
}

}  // namespace

std::shared_ptr<PlayingEffect> EffectPlayer::start(unsigned number) const {
    if (effects_->find(number) == nullptr) {
        return nullptr;
    }
    auto out = std::make_shared<PlayingEffect>();
    for (stagekit::Particle& particle : effects_->particles(number)) {
        if (particle.bendsScreen()) {
            continue;
        }
        stagekit::Emitter emitter(particle);
        out->parts.push_back({std::move(particle.textures), std::move(emitter)});
    }
    step(*out, kWarmUp);
    return out;
}

std::vector<EffectSpot> EffectPlayer::spots() const {
    const auto isOn = [&](unsigned number) { return view_.isSwitchOn(number); };
    std::vector<EffectSpot> out;
    for (const auto& [id, object] : scene_.objects()) {
        if (!object.isActor() || !view_.shows(object)) {
            continue;
        }
        if (object.name == stagekit::kEffectActor) {
            out.push_back(
                {object.params & stagekit::kEffectNumber, view_.shift(object) * placeOf(object)});
        } else if (const auto* torch = stagekit::findTorch(object.name);
                   torch != nullptr && torch->isLit(object.params, isOn)) {
            const stagekit::Placement flame{object.position + stagekit::Vec3{0, torch->height, 0}};
            for (const unsigned number : torch->flames) {
                out.push_back({number, view_.shift(object) * flame.matrix()});
            }
        }
    }
    return out;
}

void EffectPlayer::place() {
    instances_.clear();
    std::map<unsigned, std::shared_ptr<PlayingEffect>> used;
    for (const auto& [number, place] : spots()) {
        auto& effect = used[number];
        if (effect == nullptr) {
            const auto found = playing_.find(number);
            effect = found == playing_.end() ? start(number) : found->second;
        }
        if (effect != nullptr) {
            instances_.push_back({effect, place});
        }
    }
    playing_ = std::move(used);
}

bool EffectPlayer::update(float seconds) {
    if (effects_ != own_.effects()) {
        effects_ = own_.effects();
        playing_.clear();
    }
    if (effects_ == nullptr || view_.showsAsset()) {
        instances_.clear();
        return false;
    }
    place();
    owed_ += seconds * kStepsPerSecond;
    const float steps = std::floor(owed_);
    owed_ -= steps;
    for (const auto& [number, effect] : playing_) {
        if (effect != nullptr) {
            step(*effect, static_cast<int>(steps));
        }
    }
    return !instances_.empty();
}

}  // namespace stageforge
