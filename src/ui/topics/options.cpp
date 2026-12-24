#include "ui/topics/topics.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

json toJson(const stagekit::OptionValue& value) {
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

json optionsMessage(const stagekit::GameOptions& options) {
    json groups = json::array();
    for (const auto& [title, list] : options) {
        json& group = groups.emplace_back(json{{"title", title}, {"options", json::array()}});
        for (const stagekit::Option& option : list) {
            json choices = json::array();
            for (const auto& [value, label] : option.choices) {
                choices.push_back({{"value", toJson(value)}, {"label", label}});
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
                                        {"value", toJson(option.value)},
                                        {"choices", std::move(choices)},
                                        {"range", std::move(range)}});
        }
    }
    return {{"type", "options"}, {"groups", std::move(groups)}};
}

}  // namespace

void addOptions(const UiPorts& ui, Playtest& playtest) {
    ui.commands.add("setOption", [&](const json& in) {
        playtest.setOption(in.at("id").get<std::string>(), readOptionValue(in.at("value")));
    });
    ui.feed.watch(
        [&] { return std::pair(playtest.optionsRevision(), playtest.link().connected()); },
        [&] { return optionsMessage(playtest.options()); });
}

}  // namespace stageforge
