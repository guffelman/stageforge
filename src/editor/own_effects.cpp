#include "editor/own_effects.hpp"

#include "stagekit/utility/error.hpp"

namespace stageforge {

void OwnEffects::setFiles(std::shared_ptr<const stagekit::ParticleFiles> files) {
    files_ = std::move(files);
    seen_.reset();
}

void OwnEffects::watch(const std::filesystem::path& assets) {
    if (files_ == nullptr) {
        return;
    }
    Seen now{part_.revision(), {}};
    for (const nlohmann::json& effect : part_.held()) {
        if (const std::string picture = effect.at("picture"); !picture.empty()) {
            now.pictures.emplace(assets / picture, stagekit::fileTime(assets / picture));
        }
    }
    if (seen_ == now) {
        return;
    }
    seen_ = std::move(now);
    effects_.reset();
    ++revision_;
    problem_.clear();
    try {
        effects_ = std::make_shared<const stagekit::EffectSet>(
            files_, stagekit::readOwnEffects(part_.held().dump(), assets));
    } catch (const stagekit::Error& error) {
        problem_ = error.what();
    }
}

std::string OwnEffects::nameOf(unsigned number) const {
    for (const nlohmann::json& effect : part_.held()) {
        if (effect.at("number") == number) {
            return effect.at("name");
        }
    }
    return {};
}

void OwnEffects::requireBuilt() const {
    if (!problem_.empty()) {
        stagekit::fail("{}", problem_);
    }
    if (effects_ == nullptr) {
        stagekit::fail("the effects are still being read");
    }
}

}  // namespace stageforge
