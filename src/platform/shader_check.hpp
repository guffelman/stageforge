#pragma once

#include <string>

#include "stagekit/framework/framework.hpp"

namespace stageforge {

[[nodiscard]] std::string shaderProblem(const stagekit::ShaderCode& shader);

}  // namespace stageforge
