#include "ui/topics/topics.hpp"

#include <array>
#include <string_view>

#include "editor/start_game.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

const FileChoice kGame{"game", FileChoice::Dialog::OpenOne, "All files", "*"};
constexpr std::array kLogSources{"game", "engine", "mods"};
constexpr std::array kLogLevels{"debug", "info", "warning", "error"};
constexpr std::array<std::string_view, 4> kGameStates{"stopped", "starting", "playing", "stopping"};

json playMessage(const Playtest& playtest) {
    json frameworks = json::array();
    for (const auto& framework : playtest.frameworks()) {
        frameworks.push_back({{"id", framework->id()}, {"title", framework->title()}});
    }
    return {{"type", "play"},
            {"state", kGameStates[static_cast<std::size_t>(playtest.game().state())]},
            {"framework", playtest.framework().id()},
            {"frameworks", std::move(frameworks)},
            {"program", playtest.program().string()},
            {"problems", playtest.game().problems()}};
}

json logMessage(const std::vector<stagekit::LogLine>& lines) {
    json out = json::array();
    for (const stagekit::LogLine& line : lines) {
        out.push_back({{"source", kLogSources[static_cast<std::size_t>(line.source)]},
                       {"level", kLogLevels[static_cast<std::size_t>(line.level)]},
                       {"time", line.time},
                       {"mod", line.mod},
                       {"text", line.text}});
    }
    return {{"type", "log"}, {"lines", std::move(out)}};
}

void chooseGame(const UiPorts& ui, Playtest& playtest, FilePicker::Use use) {
    ui.feed.say("Where is " + playtest.framework().title() + " installed?");
    ui.picker.pick(kGame, std::move(use));
}

}  // namespace

void addPlay(const UiPorts& ui, Editor& editor, Playtest& playtest, LiveStage& live,
             Session& session) {
    ui.commands.add("playGame", [&](const json& in) {
        if (in.value("move", false)) {
            moveGame(editor, playtest, live);
        } else if (!session.mayStopGame(in)) {
            return;
        } else if (playtest.program().empty()) {
            chooseGame(ui, playtest, [&](const fs::path& program) {
                playtest.setProgram(program);
                startGame(editor, playtest, live);
            });
        } else {
            startGame(editor, playtest, live);
        }
    });
    ui.commands.add("stopGame", [&](const json& in) {
        if (session.mayStopGame(in)) {
            playtest.stop();
        }
    });
    ui.commands.add("chooseGame", [&](const json&) {
        chooseGame(ui, playtest, [&](const fs::path& program) { playtest.setProgram(program); });
    });
    ui.commands.add("framework",
                    [&](const json& in) { playtest.setFramework(in.at("id").get<std::string>()); });
    ui.feed.watch([&] { return playtest.revision(); }, [&] { return playMessage(playtest); });
    ui.feed.always([&playtest, &ui, shown = std::size_t{0}]() mutable {
        const std::vector<std::string>& problems = playtest.game().problems();
        if (problems.size() > shown) {
            ui.feed.say(problems.back(), true);
        }
        shown = problems.size();
    });
    ui.feed.always([&] {
        if (const std::vector<stagekit::LogLine> lines = playtest.takeLines(); !lines.empty()) {
            ui.feed.send(logMessage(lines));
        }
    });
}

}  // namespace stageforge
