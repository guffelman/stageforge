#include <algorithm>
#include <nlohmann/json.hpp>
#include <utility>

#include "scene/scripts.hpp"
#include "ui/open_file.hpp"
#include "ui/pick_file.hpp"
#include "ui/ui.hpp"
#include "ui/ui_messages.hpp"

namespace stageforge {

using nlohmann::json;

void Ui::addStageActions() {
    actions_["ready"] = [this](const json&) {
        ready_ = true;
        sent_ = {};
        sendStages();
        sendActors();
    };
    actions_["import"] = [this](const json&) { pickFile(window_, FileKind::Model); };
    actions_["save"] = [this](const json&) { save(); };
    actions_["ui/fatal-error"] = [](const json& in) {
        SDL_Log("interface: %s", in.dump().c_str());
    };
}

void Ui::addViewActions() {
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
        editor_.navigator().showSolids(in.at("on").get<bool>());
    };
}

void Ui::addEditActions() {
    actions_["select"] = [this](const json& in) {
        editor_.navigator().reveal(in.at("id").get<ObjectId>());
        if (in.value("frame", false)) {
            editor_.navigator().frameSelected();
        }
    };
    actions_["edit"] = [this](const json& in) {
        if (const Object* object = editor_.scene().find(in.at("id").get<ObjectId>())) {
            const Object after = readEdit(*object, in, editor_.scene());
            if (in.value("live", false)) {
                editor_.document().preview(after);
            } else {
                editor_.document().edit(after);
            }
        }
    };
    actions_["add"] = [this](const json& in) { addActor(in.at("name").get<std::string>()); };
    actions_["tool"] = [this](const json& in) {
        editor_.handles().setTool(readTool(in.at("tool").get<std::string>()));
    };
    actions_["snap"] = [this](const json& in) {
        editor_.handles().setSnapping(in.at("on").get<bool>());
    };
    actions_["ground"] = [this](const json&) { editor_.tools().dropToGround(); };
    actions_["remove"] = [this](const json&) { editor_.tools().remove(); };
    actions_["duplicate"] = [this](const json&) { editor_.tools().duplicate(); };
    actions_["undo"] = [this](const json&) { editor_.document().undo(); };
    actions_["redo"] = [this](const json&) { editor_.document().redo(); };
}

void Ui::addExitActions() {
    actions_["addExit"] = [this](const json&) { editor_.tools().addExit(); };
    actions_["addArrival"] = [this](const json&) { editor_.tools().addArrival(); };
    actions_["arrivals"] = [this](const json& in) {
        editor_.document().listArrivals(in.at("stage").get<std::string>());
    };
}

void Ui::addLeaveActions() {
    const auto leave = [this](const char* name, std::function<void(const json&)> go) {
        actions_[name] = [this, go = std::move(go)](const json& in) {
            if (in.value("save", false)) {
                save();
            }
            go(in);
        };
    };
    leave("open", [this](const json& in) {
        editor_.open(in.at("stage").get<std::string>());
        setLoading(true);
    });
    leave("create", [this](const json&) {
        editor_.create();
        sendStages();
        setLoading(true);
    });
    leave("follow", [this](const json&) {
        const Object* object = editor_.selection().object();
        if (object != nullptr && object->exit) {
            const stagekit::ExitRecord exit = *object->exit;
            setLoading(exit.stage != editor_.scene().stage());
            editor_.follow(exit);
        }
    });
    leave("quit", [this](const json&) {
        quitting_ = true;
        SDL_Event event{};
        event.type = SDL_EVENT_QUIT;
        SDL_PushEvent(&event);
    });
}

std::string Ui::selectedKey() const {
    const ActorModel* model = editor_.selection().model();
    return model != nullptr ? model->key : std::string();
}

void Ui::addAnimationActions() {
    Animations& animations = editor_.document().animations();
    actions_["play"] = [this, &animations](const json& in) {
        animations.play(selectedKey(),
                        {in.at("archive").get<std::string>(), in.at("file").get<std::string>()});
    };
    actions_["animate"] = [this, &animations](const json&) {
        if (const auto file = animations.edit(selectedKey())) {
            openBlender(*file);
        } else {
            say("Making a Blender file...");
        }
    };
    actions_["replaceClip"] = [this](const json&) { pickFile(window_, FileKind::Motion); };
    actions_["chooseMotion"] = [this, &animations](const json& in) {
        animations.chooseMotion(selectedKey(), in.at("name").get<std::string>());
    };
    actions_["makeDefault"] = [this, &animations](const json&) {
        animations.makeDefault(selectedKey());
    };
    actions_["restoreClip"] = [this, &animations](const json&) {
        animations.restore(selectedKey());
    };
}

void Ui::addScriptActions() {
    actions_["newScript"] = [this](const json&) {
        openFile(editor_.tools().newScript(playtest_.framework().templates().actor));
        sendScripts();
    };
    actions_["setScript"] = [this](const json& in) {
        editor_.tools().setScript(in.at("name").get<std::string>());
    };
    actions_["openScript"] = [this](const json& in) {
        openFile(scriptFile(editor_.document().folder(), in.at("name").get<std::string>()));
    };
    actions_["stageScript"] = [this](const json&) {
        openFile(editor_.document().stageScript(playtest_.framework().templates().stage));
        sendScripts();
    };
    actions_["showMod"] = [this](const json&) { openFolder(editor_.document().folder() / "mod"); };
}

void Ui::addPlayActions() {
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
