#include "ui/topics/option_json.hpp"

#include <utility>

#include "utility/option_value.hpp"

namespace stageforge {

using nlohmann::json;

json optionsJson(const stagekit::GameOptions& options) {
    json groups = json::array();
    for (const auto& [title, list] : options) {
        json& group = groups.emplace_back(json{{"title", title}, {"options", json::array()}});
        for (const stagekit::Option& option : list) {
            json choices = json::array();
            for (const auto& [value, label] : option.choices) {
                choices.push_back({{"value", optionToJson(value)}, {"label", label}});
            }
            json range;
            if (option.range) {
                const auto& [least, most, step] = *option.range;
                range = {{"least", least}, {"most", most}, {"step", step}};
            }
            group["options"].push_back({{"id", option.id},
                                        {"label", option.label},
                                        {"heading", option.heading},
                                        {"help", option.help},
                                        {"note", option.note},
                                        {"unit", option.unit},
                                        {"needsGame", option.needsGame},
                                        {"value", optionToJson(option.value)},
                                        {"choices", std::move(choices)},
                                        {"range", std::move(range)}});
        }
    }
    return groups;
}

}  // namespace stageforge
