#include "render/material_effects.hpp"

#include <algorithm>
#include <chrono>
#include <format>
#include <utility>

#include "render/pipeline.hpp"
#include "shaders/mesh_effect.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

std::string sourceOf(const std::string& effect) {
    std::string source(std::begin(k_mesh_effect_glsl), std::end(k_mesh_effect_glsl));
    stagekit::replaceAll(source, "EFFECT_TEXT", "#line 1\n" + effect);
    return source;
}

}  // namespace

void MaterialEffects::set(EffectTexts texts) {
    texts_ = std::move(texts);
    const auto isGone = [&](const auto& entry) { return !texts_.contains(entry.first); };
    std::erase_if(tried_, isGone);
    revision_ += static_cast<unsigned>(std::erase_if(effects_, isGone));
}

bool MaterialEffects::update() {
    if (build_.made.valid()) {
        if (build_.made.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
            return true;
        }
        finish();
        startNext();
        return true;
    }
    startNext();
    return build_.made.valid();
}

MaterialEffect* MaterialEffects::find(const std::string& name) {
    const auto found = effects_.find(name);
    return found != effects_.end() ? &found->second : nullptr;
}

void MaterialEffects::finish() {
    const CompiledShader made = build_.made.get();
    if (!texts_.contains(build_.name)) {
        return;
    }
    if (!made.problem.empty()) {
        problem_ = std::format("{}, {}", build_.name, made.problem);
        return;
    }
    effects_.insert_or_assign(
        build_.name,
        MaterialEffect{.shader = makeShader(device_, made.code, stratus::ShaderStage::Fragment),
                       .moves = build_.text.find("u_time") != std::string::npos});
}

void MaterialEffects::startNext() {
    const auto next = std::ranges::find_if(texts_, [&](const auto& entry) {
        const auto tried = tried_.find(entry.first);
        return tried == tried_.end() || tried->second != entry.second;
    });
    if (next == texts_.end()) {
        return;
    }
    const auto& [name, text] = *next;
    tried_[name] = text;
    build_ = {name, text, std::async(std::launch::async, [this, text = text] {
                  return compiler_.compile(sourceOf(text), SLANG_STAGE_FRAGMENT);
              })};
}

}  // namespace stageforge
