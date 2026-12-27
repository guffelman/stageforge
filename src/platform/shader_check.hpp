#pragma once

#include <string>

#include "stagekit/plugin/mod_builder.hpp"

namespace stageforge {

[[nodiscard]] std::string shaderProblem(const stagekit::ShaderCode& shader);

}  // namespace stageforge
