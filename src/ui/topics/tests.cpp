#include <format>
#include "project/project_tests.hpp"

#include "courage/level/exits.hpp"
#include "scene/level.hpp"
#include "stagekit/project/scripts.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/text.hpp"
#include "ui/topics/topics.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

std::string firstTest(const Document& document) {
    std::string start;
    if (const auto arrivals = level::arrivalsIn(document.scene()); !arrivals.empty()) {
        start = std::format("starts = {{ stage = {}, room = {}, spawn = {} }}, ",
                            stagekit::jsonText(document.scene().stage()), arrivals.front().room,
                            arrivals.front().spawn);
    }
    std::string text(
        stagekit::required(document.files().game().scripting(), document.files().game())
            .templates()
            .test);
    stagekit::replaceAll(text, "@start@", start);
    return text;
}

std::string_view nameOf(stagekit::TestState state) {
    switch (state) {
        case stagekit::TestState::Waiting: return "waiting";
        case stagekit::TestState::Running: return "running";
        case stagekit::TestState::Passed: return "passed";
        case stagekit::TestState::Failed: return "failed";
    }
    return {};
}

json suiteMessage(const stagekit::LiveSuite& suite) {
    json tests = json::array();
    for (const stagekit::SuiteTest& test : suite.tests()) {
        tests.push_back({{"file", test.file},
                         {"name", test.name},
                         {"state", nameOf(test.state)},
                         {"problem", test.problem},
                         {"said", test.said},
                         {"seconds", test.seconds}});
    }
    return {{"type", "suite"}, {"running", suite.running()}, {"tests", std::move(tests)}};
}

}  // namespace

void addTests(const UiPorts& ui, Editor& editor, Playtest& playtest) {
    Document& document = editor.document();
    ui.commands.add("runSuite", [&](const json& in) {
        playtest.requireConnected("tests run in the game");
        document.script().save();
        document.files().scan();
        playtest.link().runSuite(pickTests(document.files(), in.at("file").get<std::string>(),
                                           in.at("name").get<std::string>()),
                                 document.files().extensions().reader());
    });
    ui.commands.add("stopSuite", [&](const json&) { playtest.link().stopSuite(); });
    const auto open = [&](const std::string& name) {
        ui.commands.perform({{"type", "openScript"}, {"stage", stagekit::kTests}, {"name", name}});
    };
    ui.commands.add("newTest", [&document, open](const json& in) {
        open(createTest(document.files().root(), in.at("title").get<std::string>(),
                        firstTest(document)));
    });
    ui.commands.add("recordTest", [&](const json& in) {
        playtest.requireConnected("play is recorded in the game");
        playtest.link().record(in.at("on").get<bool>());
    });
    ui.feed.always([&document, &playtest, open] {
        if (const std::string text = playtest.link().takeRecording(); !text.empty()) {
            open(createTest(document.files().root(), "recorded", text));
        }
    });
    const stagekit::LiveSuite& suite = playtest.link().suite();
    ui.feed.watch([&] { return suite.revision(); }, [&] { return suiteMessage(suite); });
}

}  // namespace stageforge
