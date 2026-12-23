#include "ui/ui_commands.hpp"

#include <algorithm>
#include <nlohmann/json.hpp>
#include <utility>

#include "editor/start_game.hpp"
#include "scene/scripts.hpp"
#include "stagekit/utility/error.hpp"
#include "ui/open_file.hpp"
#include "ui/pick_file.hpp"
#include "ui/ui_messages.hpp"

namespace stageforge {

using nlohmann::json;

UiCommands::UiCommands(SDL_Window* window, Editor& editor, Playtest& playtest, UiFeed& feed)
    : window_(window), editor_(editor), playtest_(playtest), feed_(feed) {
    addStageActions();
    addViewActions();
    addEditActions();
    addExitActions();
    addPieceActions();
    addLandActions();
    addSkyActions();
    addLeaveActions();
    addAnimationActions();
    addScriptActions();
    addPlayActions();
}

void UiCommands::attempt(const std::function<void()>& action) {
    try {
        action();
    } catch (const std::exception& error) {
        feed_.say(error.what(), true);
    }
}

void UiCommands::run(std::string_view text) {
    attempt([&] { perform(json::parse(text)); });
}

void UiCommands::perform(const json& in) {
    attempt([&] {
        const auto type = in.at("type").get<std::string>();
        const auto action = actions_.find(type);
        if (action == actions_.end()) {
            stagekit::fail("there is no command called {}", type);
        }
        action->second(in);
    });
}

void UiCommands::play() {
    if (playtest_.program().empty()) {
        playAfterPick_ = true;
        chooseGame();
    } else {
        startGame(editor_, playtest_);
    }
}

void UiCommands::chooseGame() {
    feed_.say("Where is " + playtest_.framework().title() + " installed?");
    pickFile(window_, FileKind::Game);
}

void UiCommands::drop(const SDL_DropEvent& event) {
    const std::filesystem::path file = event.data;
    if (pickedKind(event) == FileKind::Game) {
        playtest_.setProgram(file);
        if (std::exchange(playAfterPick_, false)) {
            startGame(editor_, playtest_);
        }
    } else if (pickedKind(event) == FileKind::Motion || isAnimationFile(file)) {
        editor_.document().animations().replace(editor_.selection().modelKey(), file);
    } else {
        editor_.tools().addModel(file);
    }
}

void UiCommands::saveMod() {
    editor_.document().save(playtest_.framework());
    feed_.say("Saved, the mod is in " + editor_.document().modFolder().string());
}

void UiCommands::addActor(const std::string& name) {
    const auto& actors = feed_.actors();
    const auto found = std::ranges::find_if(
        actors, [&](const ActorEntry& entry) { return entry.sample.name == name; });
    if (found == actors.end()) {
        stagekit::fail("the game places no actor named {}", name);
    }
    editor_.tools().add(found->sample);
}

void UiCommands::addStageActions() {
    actions_["ready"] = [this](const json&) { feed_.start(); };
    actions_["show"] = [this](const json& in) { feed_.show(in.at("tab").get<std::string>()); };
    actions_["import"] = [this](const json&) { pickFile(window_, FileKind::Model); };
    actions_["save"] = [this](const json&) { saveMod(); };
    actions_["ui/fatal-error"] = [](const json& in) {
        SDL_Log("interface: %s", in.dump().c_str());
    };
}

void UiCommands::addViewActions() {
    actions_["viewport"] = [this](const json& in) {
        area_ = Area{in.at("x").get<float>(), in.at("y").get<float>(),
                     std::max(in.at("width").get<float>(), 1.0F),
                     std::max(in.at("height").get<float>(), 1.0F)};
    };
    actions_["layer"] = [this](const json& in) {
        editor_.navigator().showLayer(readNumber(in.at("layer")));
    };
    actions_["room"] = [this](const json& in) {
        const auto room = readNumber(in.at("room"));
        if (room && in.value("go", false)) {
            editor_.navigator().goToRoom(*room);
        } else {
            editor_.navigator().showRoom(room);
        }
    };
    actions_["hour"] = [this](const json& in) {
        editor_.navigator().setHour(in.at("hour").get<float>());
    };
    actions_["solids"] = [this](const json& in) {
        editor_.navigator().showSolids(in.value("on", !editor_.view().solids()));
    };
}

void UiCommands::addEditActions() {
    actions_["select"] = [this](const json& in) {
        if (in.value("add", false)) {
            editor_.selection().toggle(in.at("id").get<ObjectId>());
            return;
        }
        editor_.navigator().reveal(in.at("id").get<ObjectId>());
        if (in.value("frame", false)) {
            editor_.navigator().frameSelected();
        }
    };
    actions_["edit"] = [this](const json& in) {
        if (const Object* object = editor_.scene().find(in.at("id").get<ObjectId>())) {
            const Object after = readEdit(*object, in, editor_.scene());
            if (in.value("live", false)) {
                editor_.document().preview({after});
            } else {
                editor_.document().edit({after});
            }
        }
    };
    actions_["add"] = [this](const json& in) { addActor(in.at("name").get<std::string>()); };
    actions_["addShape"] = [this](const json& in) {
        editor_.tools().addShape(findShape(in.at("shape").get<std::string>()));
    };
    actions_["tool"] = [this](const json& in) {
        editor_.setMode(Mode::Edit);
        editor_.handles().setTool(readTool(in.at("tool").get<std::string>()));
    };
    actions_["snap"] = [this](const json& in) {
        editor_.handles().setSnapping(in.value("on", !editor_.handles().snapping()));
    };
    actions_["ground"] = [this](const json&) { editor_.tools().dropToGround(); };
    actions_["remove"] = [this](const json&) { editor_.tools().remove(); };
    actions_["duplicate"] = [this](const json&) { editor_.tools().duplicate(); };
    actions_["deselect"] = [this](const json&) {
        editor_.setMode(Mode::Edit);
        editor_.selection().clear();
    };
    actions_["selectAll"] = [this](const json&) { editor_.tools().selectAll(); };
    actions_["copy"] = [this](const json&) { editor_.tools().copy(); };
    actions_["paste"] = [this](const json&) { editor_.tools().paste(); };
    actions_["frame"] = [this](const json&) { editor_.navigator().frameSelected(); };
    actions_["undo"] = [this](const json&) { editor_.document().undo(); };
    actions_["redo"] = [this](const json&) { editor_.document().redo(); };
}

void UiCommands::addExitActions() {
    actions_["addExit"] = [this](const json&) { editor_.tools().addExit(); };
    actions_["addArrival"] = [this](const json&) { editor_.tools().addArrival(); };
    actions_["arrivals"] = [this](const json& in) {
        editor_.document().listArrivals(in.at("stage").get<std::string>());
    };
}

void UiCommands::addPieceActions() {
    actions_["mode"] = [this](const json& in) {
        editor_.setMode(readMode(in.at("mode").get<std::string>()));
    };
    actions_["keepPiece"] = [this](const json& in) {
        const auto title = in.at("title").get<std::string>();
        editor_.pieceTool().keep(title);
        feed_.say("Kept " + title + ". It is under Pieces, ready for your own stages");
    };
    actions_["clearPiece"] = [this](const json&) { editor_.pieceTool().reset(); };
    actions_["addPiece"] = [this](const json& in) {
        editor_.shelf().place(in.at("title").get<std::string>());
    };
    actions_["removePiece"] = [this](const json& in) {
        editor_.shelf().remove(in.at("title").get<std::string>());
    };
}

void UiCommands::addLandActions() {
    actions_["addLand"] = [this](const json&) {
        editor_.landTool().addLand();
        editor_.setMode(Mode::Land);
    };
    actions_["brush"] = [this](const json& in) { readBrush(in, editor_.landTool().brush()); };
    actions_["resizeBrush"] = [this](const json& in) {
        Brush& brush = editor_.landTool().brush();
        brush.setRadius(brush.radius * in.at("by").get<float>());
    };
}

void UiCommands::addSkyActions() {
    actions_["addWeather"] = [this](const json&) { editor_.tools().addWeather(); };
    actions_["addLight"] = [this](const json&) {
        editor_.setMode(Mode::Edit);
        editor_.tools().addLight();
    };
    actions_["takeSky"] = [this](const json& in) {
        editor_.document().takeSky(in.at("stage").get<std::string>());
    };
}

bool UiCommands::mayLeave(const json& in) {
    if (!editor_.document().unsaved()) {
        return true;
    }
    const auto save = in.find("save");
    if (save == in.end()) {
        feed_.confirm(in);
        return false;
    }
    if (save->get<bool>()) {
        saveMod();
    }
    return true;
}

void UiCommands::addLeaveActions() {
    const auto leave = [this](const char* name, Action go) {
        actions_[name] = [this, go = std::move(go)](const json& in) {
            if (mayLeave(in)) {
                go(in);
            }
        };
    };
    leave("open", [this](const json& in) {
        editor_.open(in.at("stage").get<std::string>());
        feed_.setLoading(true);
    });
    leave("create", [this](const json&) {
        editor_.create();
        feed_.sendStages();
        feed_.setLoading(true);
    });
    leave("quit", [this](const json&) { quitting_ = true; });
    actions_["follow"] = [this](const json& in) { followExit(in); };
}

void UiCommands::followExit(const json& in) {
    const Object* object = editor_.selection().object();
    if (object == nullptr || !object->exit) {
        return;
    }
    const stagekit::ExitRecord exit = *object->exit;
    const bool leaves = exit.stage != editor_.scene().stage();
    if (leaves && !mayLeave(in)) {
        return;
    }
    editor_.follow(exit);
    feed_.setLoading(leaves);
}

void UiCommands::addAnimationActions() {
    Animations& animations = editor_.document().animations();
    actions_["play"] = [this, &animations](const json& in) {
        animations.play(editor_.selection().modelKey(),
                        {in.at("archive").get<std::string>(), in.at("file").get<std::string>()});
    };
    actions_["animate"] = [this, &animations](const json&) {
        if (const auto file = animations.edit(editor_.selection().modelKey())) {
            openBlender(*file);
        } else {
            feed_.say("Making a Blender file...");
        }
    };
    actions_["replaceClip"] = [this](const json&) { pickFile(window_, FileKind::Motion); };
    actions_["chooseMotion"] = [this, &animations](const json& in) {
        animations.chooseMotion(editor_.selection().modelKey(), in.at("name").get<std::string>());
    };
    actions_["makeDefault"] = [this, &animations](const json&) {
        animations.makeDefault(editor_.selection().modelKey());
    };
    actions_["restoreClip"] = [this, &animations](const json&) {
        animations.restore(editor_.selection().modelKey());
    };
}

void UiCommands::addScriptActions() {
    actions_["newScript"] = [this](const json&) {
        openFile(editor_.tools().newScript(playtest_.framework().templates().actor));
        feed_.sendScripts();
    };
    actions_["setScript"] = [this](const json& in) {
        editor_.tools().setScript(in.at("name").get<std::string>());
    };
    actions_["openScript"] = [this](const json& in) {
        openFile(scriptFile(editor_.document().folder(), in.at("name").get<std::string>()));
    };
    actions_["stageScript"] = [this](const json&) {
        openFile(editor_.document().stageScript(playtest_.framework().templates().stage));
        feed_.sendScripts();
    };
    actions_["showMod"] = [this](const json&) { openFolder(editor_.document().modFolder()); };
}

void UiCommands::addPlayActions() {
    actions_["playGame"] = [this](const json&) { play(); };
    actions_["stopGame"] = [this](const json&) { playtest_.stop(); };
    actions_["chooseGame"] = [this](const json&) {
        playAfterPick_ = false;
        chooseGame();
    };
    actions_["framework"] = [this](const json& in) {
        playtest_.setFramework(in.at("id").get<std::string>());
    };
}

}  // namespace stageforge
