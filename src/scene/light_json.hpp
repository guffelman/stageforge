#pragma once

#include <filesystem>
#include <nlohmann/json_fwd.hpp>

#include "scene/stage_light.hpp"

namespace stageforge {

[[nodiscard]] nlohmann::json lightToJson(const StageLight& light);
[[nodiscard]] StageLight readFirstLight(const std::filesystem::path& file);
[[nodiscard]] StageLight readLight(const nlohmann::json& in);

}  // namespace stageforge
