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
#include "ui/pick_file.hpp"
#include "ui/ui_messages.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

std::string toText(const json& event) {
    return event.dump(-1, ' ', false, json::error_handler_t::replace);
}

}  // namespace

Ui::Ui(SDL_Window* window, SDL_GPUDevice* device, Editor& editor, Playtest& playtest,
       const std::filesystem::path& assets)
    : window_(window), editor_(editor), playtest_(playtest) {
    addStageActions();
    addViewActions();
    addEditActions();
    addExitActions();
    addLeaveActions();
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
    pickFile(window_, FileKind::Game);
}

void Ui::drop(const SDL_DropEvent& event) {
    const std::filesystem::path file = event.data;
    if (pickedKind(event) == FileKind::Game) {
        playtest_.setProgram(file);
        if (std::exchange(playAfterPick_, false)) {
            startGame(editor_, playtest_);
        }
    } else if (pickedKind(event) == FileKind::Motion || isAnimationFile(file)) {
        editor_.document().animations().replace(selectedKey(), file);
    } else {
        editor_.tools().addModel(file);
    }
}

void Ui::save() {
    editor_.document().save(playtest_.framework());
    say("Saved, the mod is in " + (editor_.document().folder() / "mod").string());
}

void Ui::confirmQuit() { push({{"type", "quitting"}}); }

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

void Ui::setArrivals(const ArrivalList& list) { push(arrivalsMessage(list)); }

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
    const std::pair revision(document.revision(), editor_.view().revision());
    if (!document.previewing() && sent_.revision != revision) {
        sent_.revision = revision;
        sendIfNew(sent_.scene, toText(sceneMessage(editor_)));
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
