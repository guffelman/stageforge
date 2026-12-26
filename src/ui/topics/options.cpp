#include "stagekit/framework/option_json.hpp"
#include "ui/topics/option_json.hpp"
#include "ui/topics/topics.hpp"

namespace stageforge {
using nlohmann::json;

void addOptions(const UiPorts& ui, Playtest& playtest) {
    ui.commands.add("setOption", [&](const json& in) {
        playtest.setOption(in.at("id").get<std::string>(),
                           stagekit::readOptionValue(in.at("value")));
    });
    ui.feed.watch(
        [&] { return std::pair(playtest.optionsRevision(), playtest.link().connected()); },
        [&] { return json{{"type", "options"}, {"groups", optionsJson(playtest.options())}}; });
}

}  // namespace stageforge
