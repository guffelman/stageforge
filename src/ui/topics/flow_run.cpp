#include <utility>

#include "stagekit/framework/option_json.hpp"
#include "ui/topics/topics.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

json flowMessage(Playtest& playtest) {
    const FlowWatch& watch = playtest.flow();
    const auto& flow = playtest.link().game().flow;
    json out{{"type", "flowRun"}, {"text", watch.text()}, {"run", nullptr}};
    if (watch.text().empty() || !flow || flow->version != watch.version()) {
        return out;
    }
    json steps = json::array();
    for (const auto& [at, count] : flow->steps) {
        steps.push_back({at, count});
    }
    json values = json::array();
    for (const auto& [span, value] : flow->values) {
        values.push_back({span.first, span.second, value});
    }
    out["run"] = {{"steps", std::move(steps)},
                  {"values", std::move(values)},
                  {"paused", flow->paused ? json(*flow->paused) : json(nullptr)}};
    return out;
}

}  // namespace

void addFlowRun(const UiPorts& ui, Editor& editor, Playtest& playtest) {
    const auto tell = [&ui](bool failed, const std::string& text) {
        if (failed) {
            ui.feed.say(text.empty() ? "The game did not answer" : text, true);
        }
    };
    ui.commands.add("watchFlow", [&](const json& in) {
        const auto& script = editor.document().script().script();
        if (in.at("on").get<bool>() && script) {
            playtest.flow().follow(script->file);
        } else {
            playtest.flow().stop();
        }
    });
    ui.commands.add("pauseFlow", [&](const json& in) {
        const json& at = in.at("at");
        playtest.link().pauseFlow(at.is_null() ? std::nullopt
                                               : std::optional(at.get<std::size_t>()));
    });
    ui.commands.add("forceFlow", [&playtest, tell](const json& in) {
        playtest.requireConnected("flows run in the game");
        playtest.link().forceFlow(in.at("first").get<std::size_t>(),
                                  in.at("last").get<std::size_t>(), tell);
    });
    ui.commands.add("tryFlow", [&playtest, tell](const json& in) {
        playtest.requireConnected("flows run in the game");
        std::vector<stagekit::OptionValue> given;
        for (const json& value : in.at("given")) {
            given.push_back(stagekit::readOptionValue(value));
        }
        playtest.link().tryFlow(in.at("script").get<std::string>(),
                                in.at("method").get<std::string>(), given, tell);
    });
    ui.feed.watch(
        [&] { return std::pair(playtest.link().game().flowHeard, playtest.flow().version()); },
        [&] { return flowMessage(playtest); });
}

}  // namespace stageforge
