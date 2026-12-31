#include "platform/shader_check.hpp"

#include "platform/shader_compiler.hpp"

namespace stageforge {

std::string shaderProblem(const stagekit::ShaderCode& shader) {
    static ShaderCompiler compiler;
    return compiler.compile(shader.hlsl, shader.vertex ? SLANG_STAGE_VERTEX : SLANG_STAGE_FRAGMENT)
        .problem;
}

}  // namespace stageforge
