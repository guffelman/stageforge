#pragma once

#include <nlohmann/json_fwd.hpp>

#include "stagekit/formats/layout.hpp"

namespace stageforge {

[[nodiscard]] nlohmann::json exitToJson(const stagekit::ExitRecord& exit);
[[nodiscard]] stagekit::ExitRecord readExit(const nlohmann::json& in);

}  // namespace stageforge
