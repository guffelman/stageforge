#pragma once

#include <nlohmann/json_fwd.hpp>

#include "scene/model_edit.hpp"

namespace stageforge {

[[nodiscard]] nlohmann::json materialToJson(const MaterialEdit& material);
[[nodiscard]] nlohmann::json lookToJson(const stagekit::MaterialLook& look);
void readMaterial(const nlohmann::json& in, MaterialEdit& material);

}  // namespace stageforge
