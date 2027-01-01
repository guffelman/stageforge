#include <format>
#include "project/project_tests.hpp"

#include "courage/level/exits.hpp"
#include "scene/level.hpp"
#include "stagekit/project/scripts.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/text.hpp"
#include "ui/topics/topics.hpp"
#include "ui/ui_assets.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr std::string_view kSavedPhotos = "photos";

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

std::string pictureOf(const std::filesystem::path& file, const TestPhotos& photos) {
    if (file.empty()) {
        return {};
    }
    const std::filesystem::path place = file.lexically_relative(photos.folder());
    return (std::filesystem::path(kTestPhotos) / place).generic_string();
}

std::string problemOf(const TestPhoto& photo) {
    return photo.problem.empty()
               ? photo.change
               : std::format("the picture {} was not taken: {}", photo.name, photo.problem);
}

json suiteMessage(const stagekit::LiveSuite& suite, const TestPhotos& photos) {
    json tests = json::array();
    for (std::size_t number = 0; number < suite.tests().size(); ++number) {
        const stagekit::SuiteTest& test = suite.tests()[number];
        json pictures = json::array();
        std::string problem;
        for (const TestPhoto& photo : photos.of(number)) {
            pictures.push_back({{"name", photo.name},
                                {"taken", pictureOf(photo.taken, photos)},
                                {"saved", pictureOf(photo.saved, photos)},
                                {"change", photo.change},
                                {"problem", photo.problem}});
            problem = problem.empty() ? problemOf(photo) : problem;
        }
        stagekit::TestState state = test.state;
        if (state != stagekit::TestState::Passed) {
            problem = test.problem;
        } else if (!problem.empty()) {
            state = stagekit::TestState::Failed;
        } else if (photos.of(number).size() < test.photos.size()) {
            state = stagekit::TestState::Running;
        }
        tests.push_back({{"number", number},
                         {"file", test.file},
                         {"name", test.name},
                         {"state", nameOf(state)},
                         {"problem", problem},
                         {"said", test.said},
                         {"photos", std::move(pictures)},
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
        const std::vector<stagekit::TestScript> tests = pickTests(
            document.files(), in.at("file").get<std::string>(), in.at("name").get<std::string>());
        playtest.photos().begin(document.files().root() / stagekit::kTests / kSavedPhotos);
        playtest.link().runSuite(tests, document.files().extensions().reader());
    });
    ui.commands.add("keepPhoto", [&](const json& in) {
        playtest.photos().keep(in.at("test").get<std::size_t>(), in.at("photo").get<std::size_t>());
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
    const TestPhotos& photos = playtest.photos();
    ui.feed.watch([&] { return std::pair(suite.revision(), photos.revision()); },
                  [&] { return suiteMessage(suite, photos); });
}

}  // namespace stageforge
