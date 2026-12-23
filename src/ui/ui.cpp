#include "ui/ui.hpp"

#include <creact/creact_sdl.h>
#include <creact/modules/browser_layout.hpp>
#include <creact/modules/svg_raster.hpp>

#include <algorithm>
#include <array>
#include <nlohmann/json.hpp>
#include <utility>

#include "editor/start_game.hpp"
#include "scene/scripts.hpp"
#include "stagekit/utility/error.hpp"
#include "ui/open_file.hpp"
#include "ui/ui_messages.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr const char* kModelDrop = "model";
constexpr const char* kMotionDrop = "motion";
constexpr const char* kGameDrop = "game";
constexpr SDL_DialogFileFilter kModelFiles{"Models", "glb;gltf;blend"};
constexpr SDL_DialogFileFilter kMotionFiles{"Animations", "fbx;bvh;glb;gltf;blend;bck"};

std::string toText(const json& event) {
    return event.dump(-1, ' ', false, json::error_handler_t::replace);
}

void pickFile(SDL_Window* window, const char* kind, const SDL_DialogFileFilter* filter, bool many) {
    const auto chosen = [](void* source, const char* const* files, int) {
        if (files == nullptr) {
            SDL_Log("the file dialog did not open: %s", SDL_GetError());
            return;
        }
        for (; *files != nullptr; ++files) {
            SDL_Event event{};
            event.type = SDL_EVENT_DROP_FILE;
            event.drop.data = SDL_strdup(*files);
            event.drop.source = static_cast<const char*>(source);
            SDL_PushEvent(&event);
        }
    };
    SDL_ShowOpenFileDialog(chosen, const_cast<char*>(kind), window, filter,
                           filter != nullptr ? 1 : 0, nullptr, many);
}

}  // namespace

Ui::Ui(SDL_Window* window, SDL_GPUDevice* device, Editor& editor, Playtest& playtest,
       const std::filesystem::path& assets)
    : window_(window), editor_(editor), playtest_(playtest) {
    addStageActions();
    addEditActions();
    addAnimationActions();
    addScriptActions();
    addPlayActions();
    creact::Host::CreateInfo info;
    info.nativeWindow = window;
    info.nativeDevice = device;
    info.backend = CREACT_RENDER_BACKEND_SDL3GPU;
    SDL_GetWindowSize(window, &info.logicalWidth, &info.logicalHeight);
    info.deviceScale = SDL_GetWindowPixelDensity(window);
    info.assetsRoot = assets.string();
    info.router = this;
    info.availableModules = {creact::browserLayout(), creact::svgRaster()};
    info.conventions.colorScheme = CREACT_COLOR_SCHEME_DARK;
    host_ = std::make_unique<creact::Host>(std::move(info));
    if (!host_->ok()) {
        stagekit::fail("interface: {}", host_->lastError());
    }
    host_->setCursorSink([](creact_cursor shape) { creact_sdl_set_cursor(shape); });
    host_->setTextInputSink([this](bool active, float x, float y, float w, float h, float) {
        typing_ = active;
        if (active) {
            const SDL_Rect area{static_cast<int>(x), static_cast<int>(y), static_cast<int>(w),
                                static_cast<int>(h)};
            SDL_SetTextInputArea(window_, &area, 0);
            SDL_StartTextInput(window_);
        } else {
            SDL_StopTextInput(window_);
        }
    });
}

void Ui::addStageActions() {
    actions_["ready"] = [this](const json&) {
        ready_ = true;
        sent_ = {};
        sendStages();
        sendActors();
    };
    actions_["open"] = [this](const json& in) {
        editor_.open(in.at("stage").get<std::string>());
        setLoading(true);
    };
    actions_["create"] = [this](const json&) {
        editor_.create();
        sendStages();
        setLoading(true);
    };
    actions_["import"] = [this](const json&) { pickFile(window_, kModelDrop, &kModelFiles, true); };
    actions_["save"] = [this](const json&) { save(); };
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
    actions_["ui/fatal-error"] = [](const json& in) {
        SDL_Log("interface: %s", in.dump().c_str());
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
            const Object after = readEdit(*object, in);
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
    actions_["replaceClip"] = [this](const json&) {
        pickFile(window_, kMotionDrop, &kMotionFiles, false);
    };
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

void Ui::play() {
    if (playtest_.program().empty()) {
        playAfterPick_ = true;
        chooseGame();
    } else {
        startGame(editor_, playtest_);
    }
}

void Ui::chooseGame() {
    say("Where is " + playtest_.framework().title() + " installed?");
    pickFile(window_, kGameDrop, nullptr, false);
}

void Ui::drop(const SDL_DropEvent& event) {
    const std::filesystem::path file = event.data;
    if (event.source == kGameDrop) {
        playtest_.setProgram(file);
        if (std::exchange(playAfterPick_, false)) {
            startGame(editor_, playtest_);
        }
    } else if (event.source == kMotionDrop || isAnimationFile(file)) {
        editor_.document().animations().replace(selectedKey(), file);
    } else {
        editor_.tools().addModel(file);
    }
}

void Ui::save() {
    editor_.document().save(playtest_.framework());
    say("Saved, the mod is in " + (editor_.document().folder() / "mod").string());
}

void Ui::onDispatch(std::string_view text) {
    try {
        const json in = json::parse(text);
        const auto action = actions_.find(in.at("type").get<std::string>());
        if (action != actions_.end()) {
            action->second(in);
        }
    } catch (const std::exception& error) {
        say(error.what(), true);
    }
}

void Ui::onQuery(std::string name, std::string, std::function<void(bool, std::string)> done) {
    done(false, "unknown query " + name);
}

bool Ui::handle(const SDL_Event& event) {
    std::array<creact_event, 4> events{};
    const std::size_t count = creact_events_from_sdl(&event, SDL_GetWindowPixelDensity(window_),
                                                     events.data(), events.size());
    bool used = false;
    for (std::size_t index = 0; index < count; ++index) {
        used = host_->handleEvent(events[index]) || used;
    }
    return used;
}

void Ui::tick(float seconds) {
    sync();
    host_->tick(seconds);
}

void Ui::draw(const Frame& frame) {
    host_->renderInto(frame.commands, frame.target, static_cast<int>(frame.width),
                      static_cast<int>(frame.height));
}

void Ui::push(const json& event) { host_->pushEvent(toText(event)); }

void Ui::setStages(std::vector<std::string> names) {
    stages_ = std::move(names);
    sendStages();
}

void Ui::setActors(std::vector<ActorEntry> actors) {
    actors_ = std::move(actors);
    sendActors();
}

void Ui::addActor(const std::string& name) {
    const auto found = std::ranges::find_if(
        actors_, [&](const ActorEntry& entry) { return entry.sample.name == name; });
    if (found == actors_.end()) {
        stagekit::fail("the game places no actor named {}", name);
    }
    editor_.tools().add(found->sample);
}

void Ui::setLoading(bool active) { push({{"type", "loading"}, {"active", active}}); }

void Ui::say(const std::string& message, bool failed) {
    push({{"type", "message"}, {"text", message}, {"failed", failed}});
}

void Ui::sendStages() {
    push({{"type", "stages"},
          {"names", stages_},
          {"own", editor_.document().projects().customStages()}});
}

void Ui::sendActors() { push(actorsMessage(actors_)); }

void Ui::sendScripts() {
    push({{"type", "scripts"}, {"names", scriptsIn(editor_.document().folder())}});
}

void Ui::sendPlay() {
    push(playMessage(playtest_));
    const std::vector<std::string>& problems = playtest_.game().problems();
    if (problems.size() > shownProblems_) {
        say(problems.back(), true);
    }
    shownProblems_ = problems.size();
}

void Ui::sync() {
    if (!ready_) {
        return;
    }
    const auto sendIfNew = [&](std::string& sent, std::string text) {
        if (text != sent) {
            sent = std::move(text);
            host_->pushEvent(sent);
        }
    };
    if (sent_.play != playtest_.revision()) {
        sent_.play = playtest_.revision();
        sendPlay();
    }
    Document& document = editor_.document();
    if (!document.previewing() && sent_.revision != document.revision()) {
        sent_.revision = document.revision();
        sendIfNew(sent_.scene, toText(sceneMessage(editor_.scene())));
    }
    if (sent_.stage != editor_.scene().stage()) {
        sent_.stage = editor_.scene().stage();
        sendScripts();
    }
    Animations& animations = document.animations();
    if (const ActorModel* model = editor_.selection().model()) {
        animations.listClips(*model);
    }
    const std::pair clips(animations.revision(), selectedKey());
    if (sent_.clips != clips) {
        sent_.clips = clips;
        push(clipsMessage(animations, clips.second));
    }
    sendIfNew(sent_.state, toText(stateMessage(editor_)));
}

}  // namespace stageforge
