#pragma once

#include <future>
#include <map>
#include <string>
#include <utility>

#include "assets/material.hpp"
#include "platform/shader_compiler.hpp"
#include "render/gpu.hpp"

namespace stageforge {

using EffectTexts = std::map<std::string, std::string>;

struct MaterialEffect {
    GpuShader shader;
    std::map<RenderState, GpuPipeline> pipelines;
    bool moves = false;
};

class MaterialEffects {
public:
    explicit MaterialEffects(stratus::Device& device) : device_(device) {}

    void set(EffectTexts texts);
    [[nodiscard]] bool update();
    [[nodiscard]] MaterialEffect* find(const std::string& name);
    [[nodiscard]] std::string takeProblem() { return std::exchange(problem_, {}); }

private:
    struct Build {
        std::string name;
        std::string text;
        std::future<CompiledShader> made;
    };

    void finish();
    void startNext();

    stratus::Device& device_;
    ShaderCompiler compiler_;
    EffectTexts texts_;
    EffectTexts tried_;
    std::map<std::string, MaterialEffect> effects_;
    std::string problem_;
    Build build_;
};

}  // namespace stageforge
