#include "ui/topics/topics.hpp"

#include <array>
#include <string_view>
#include <utility>

#include "editor/start_game.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

const FileChoice kGame{"game", FileChoice::Dialog::OpenOne, "All files", "*"};
const FileChoice kSave{"save", FileChoice::Dialog::OpenOne, "Save files", "gci"};
const FileChoice kSaveFolder{"saveFolder", FileChoice::Dialog::OpenFolder};
constexpr std::array kLogSources{"game", "engine", "mods", "command"};
constexpr std::array kLogLevels{"debug", "info", "warning", "error"};
constexpr std::array<std::string_view, 4> kGameStates{"stopped", "starting", "playing", "stopping"};

json gameMessage(const fs::path& file, const stagekit::SavedGame& game) {
    return {{"file", file.string()},
            {"name", file.stem().string()},
            {"slot", game.slot},
            {"player", game.player},
            {"stage", game.stage}};
}

json savesMessage(const SaveLibrary& library) {
    json folders = json::array();
    for (const SaveFolder& folder : library.folders()) {
        json games = json::array();
        for (const auto& [file, saved] : folder.files) {
            for (const stagekit::SavedGame& game : saved) {
                games.push_back(gameMessage(file, game));
            }
        }
        folders.push_back({{"title", folder.title},
                           {"path", folder.path.string()},
                           {"added", folder.added},
                           {"games", std::move(games)}});
    }
    json out{{"type", "saves"}, {"folders", std::move(folders)}, {"chosen", nullptr}};
    if (const auto chosen = library.chosen()) {
        out["chosen"] = {{"file", chosen->file.string()},
                         {"name", chosen->file.stem().string()},
                         {"slot", chosen->slot}};
    }
    return out;
}

json partsOf(const stagekit::IGame& game) {
    json out = json::array();
    for (const auto& [name, has] :
         {std::pair("mods", game.mods() != nullptr),
          std::pair("scripting", game.scripting() != nullptr),
          std::pair("launcher", game.launcher() != nullptr),
          std::pair("saves", game.saves() != nullptr),
          std::pair("options", game.options() != nullptr), std::pair("log", game.log() != nullptr),
          std::pair("worlds", game.worlds() != nullptr)}) {
        if (has) {
            out.push_back(name);
        }
    }
    return out;
}

json playMessage(const Playtest& playtest) {
    json frameworks = json::array();
    for (const auto& game : playtest.games()) {
        const stagekit::PlaceWord word = game->placeWord();
        frameworks.push_back({{"id", game->id()},
                              {"title", game->title()},
                              {"place", {{"one", word.one}, {"many", word.many}}}});
    }
    return {{"type", "play"},
            {"state", kGameStates[static_cast<std::size_t>(playtest.game().state())]},
            {"framework", playtest.chosenGame().id()},
            {"frameworks", std::move(frameworks)},
            {"parts", partsOf(playtest.chosenGame())},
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
    (void)stagekit::required(playtest.chosenGame().launcher(), playtest.chosenGame());
    ui.feed.say("Where is " + playtest.chosenGame().title() + " installed?");
    ui.picker.pick(kGame, std::move(use));
}

}  // namespace

void addPlay(const UiPorts& ui, Editor& editor, Playtest& playtest, LiveStage& live,
             Session& session) {
    ui.commands.add("playGame", [&](const json& in) {
        if (in.value("move", false)) {
            moveGame(editor, playtest, live, live.startPoint());
        } else if (!session.mayStopGame(in)) {
            return;
        } else if (session.needsDisc()) {
            ui.feed.confirm(in, "disc");
        } else if (playtest.program().empty() && !in.value("choose", false)) {
            ui.feed.confirm(in, "program");
        } else if (playtest.program().empty()) {
            chooseGame(ui, playtest, [&](const fs::path& program) {
                playtest.setProgram(program);
                startGame(editor, playtest, live, live.startPoint());
            });
        } else {
            startGame(editor, playtest, live, live.startPoint());
        }
    });
    ui.commands.add("testObject", [&](const json& in) {
        const Object* object = editor.scene().find(in.at("id").get<ObjectId>());
        if (object == nullptr) {
            stagekit::fail("this object is gone");
        }
        std::vector<stagekit::StageBit> bits;
        for (const json& bit : in.at("bits")) {
            bits.push_back({.kind = bit.at("kind").get<std::string>(),
                            .number = bit.at("number").get<unsigned>(),
                            .on = bit.at("on").get<bool>()});
        }
        testObject(editor, playtest, live, *object, std::move(bits));
    });
    ui.commands.add("stopGame", [&](const json& in) {
        if (session.mayStopGame(in)) {
            playtest.stop();
        }
    });
    ui.commands.add("chooseGame", [&](const json&) {
        chooseGame(ui, playtest, [&](const fs::path& program) { playtest.setProgram(program); });
    });
    ui.commands.add("runCode",
                    [&](const json& in) { playtest.runCode(in.at("code").get<std::string>()); });
    ui.commands.add("framework",
                    [&](const json& in) { session.useGame(in.at("id").get<std::string>()); });
    ui.feed.watch([&] { return playtest.revision(); }, [&] { return playMessage(playtest); });
    ui.feed.always([&playtest, &ui, shown = std::size_t{0}]() mutable {
        const std::vector<std::string>& problems = playtest.game().problems();
        if (problems.size() > shown) {
            ui.feed.send({{"type", "message"},
                          {"text", problems.back()},
                          {"failed", true},
                          {"hasLog", playtest.chosenGame().log() != nullptr}});
        }
        shown = problems.size();
    });
    ui.feed.always([&] {
        if (const std::vector<stagekit::LogLine> lines = playtest.takeLines(); !lines.empty()) {
            ui.feed.send(logMessage(lines));
        }
    });
}

void addSaves(const UiPorts& ui, SaveLibrary& saves) {
    ui.commands.add("chooseSave", [&](const json&) {
        ui.picker.pick(kSave, [&](const fs::path& file) { saves.chooseFile(file); });
    });
    ui.commands.add("useSave", [&](const json& in) {
        const auto file = in.find("file");
        saves.choose(file == in.end()
                         ? std::nullopt
                         : std::optional(stagekit::SaveChoice{file->get<std::string>(),
                                                              in.at("slot").get<unsigned>()}));
    });
    ui.commands.add("showSaves", [&](const json&) { ui.feed.send({{"type", "showSaves"}}); });
    ui.commands.add("findSaves", [&](const json&) { saves.scan(); });
    ui.commands.add("addSaves", [&](const json&) {
        ui.picker.pick(kSaveFolder, [&](const fs::path& folder) { saves.addFolder(folder); });
    });
    ui.commands.add("removeSaves", [&](const json& in) {
        saves.removeFolder(in.at("folder").get<std::string>());
    });
    ui.feed.watch([&] { return saves.revision(); }, [&] { return savesMessage(saves); });
}

}  // namespace stageforge
