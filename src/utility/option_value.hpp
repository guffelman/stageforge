#pragma once

#include <nlohmann/json.hpp>
#include <vector>

#include "stagekit/framework/script_info.hpp"

namespace stageforge {

[[nodiscard]] nlohmann::json optionToJson(const stagekit::OptionValue& value);
[[nodiscard]] stagekit::OptionValue readOptionValue(const nlohmann::json& in);
[[nodiscard]] nlohmann::json propertiesToJson(
    const std::vector<stagekit::ScriptProperty>& properties);

}  // namespace stageforge
