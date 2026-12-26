#include "utility/option_value.hpp"

namespace stageforge {

using nlohmann::json;

json optionToJson(const stagekit::OptionValue& value) {
    return std::visit([](const auto& held) { return json(held); }, value);
}

stagekit::OptionValue readOptionValue(const json& in) {
    if (in.is_boolean()) {
        return in.get<bool>();
    }
    if (in.is_number()) {
        return in.get<double>();
    }
    return in.get<std::string>();
}

json propertiesToJson(const std::vector<stagekit::ScriptProperty>& properties) {
    json out = json::array();
    for (const auto& [name, value] : properties) {
        out.push_back({{"name", name}, {"value", optionToJson(value)}});
    }
    return out;
}

}  // namespace stageforge
