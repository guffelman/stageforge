#pragma once

#include <slang-com-ptr.h>
#include <slang.h>

#include <cstddef>
#include <string>
#include <vector>

namespace stageforge {

struct CompiledShader {
    std::vector<std::byte> code;
    std::string problem;
};

class ShaderCompiler {
public:
    [[nodiscard]] CompiledShader compile(const std::string& source, SlangStage stage);

private:
    [[nodiscard]] slang::IGlobalSession& compiler();

    Slang::ComPtr<slang::IGlobalSession> compiler_;
};

}  // namespace stageforge
