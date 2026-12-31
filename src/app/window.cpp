#include "app/window.hpp"

#include <algorithm>
#include <format>
#include <nlohmann/json.hpp>
#include <utility>

#include "courage/level/light_json.hpp"
#include "platform/shader_check.hpp"
#include "scene/level.hpp"
#include "stagekit/utility/error.hpp"
#include "ui/open_file.hpp"
#include "utility/overloaded.hpp"

namespace stageforge {
namespace {

constexpr int kIdleWait = 250;
constexpr Uint64 kFileCheck = SDL_MS_TO_NS(250);
constexpr int kListeningWait = 50;
constexpr float kMaxStep = 0.05F;

void check(bool ok) {
    if (!ok) {
        stagekit::fail("{}", SDL_GetError());
    }
}

std::filesystem::path dataFolder() {
    char* folder = SDL_GetPrefPath(nullptr, "stageforge");
    std::filesystem::path out = folder != nullptr ? folder : "";
    SDL_free(folder);
    return out;
}

std::filesystem::path unnamedProject(const std::filesystem::path& data) {
    const char* documents = SDL_GetUserFolder(SDL_FOLDER_DOCUMENTS);
    return (documents != nullptr ? std::filesystem::path(documents) / "Stageforge" : data) /
           "My Mod";
}

std::filesystem::path freeName(const std::filesystem::path& wanted) {
    std::filesystem::path out = wanted;
    for (int number = 2; std::filesystem::exists(out); ++number) {
        out = wanted;
        out += std::format(" {}", number);
    }
    return out;
}

}  // namespace

Window::Window(Options options) : options_(std::move(options)), seconds_(options_.seconds) {
    if (options_.hidden()) {
        SDL_SetHint(SDL_HINT_MAC_BACKGROUND_APP, "1");
    }
    check(SDL_Init(SDL_INIT_VIDEO));
    const SDL_WindowFlags hidden = options_.hidden() ? SDL_WINDOW_HIDDEN : 0;
    window_ = SDL_CreateWindow("stageforge", 1440, 900,
                               SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | hidden);
    check(window_ != nullptr);
    graphics_ = std::make_unique<Graphics>(window_, options_.hidden());
    const std::filesystem::path program = SDL_GetBasePath();
    actorModels_ = ActorModels::read(program / "data/actor_models.json");
    plugins_ = stagekit::loadPlugins(stagekit::installedPlugins());
    loader_ = std::make_unique<Loader>(
        options_.disc, actorModels_,
        [] {
            SDL_Event event{};
            event.type = SDL_EVENT_USER;
            SDL_PushEvent(&event);
        },
        plugins_->formats);
    const auto data = options_.data.empty() ? dataFolder() : options_.data;
    recent_ = std::make_unique<RecentProjects>(data / "projects.json");
    playtest_ = std::make_unique<Playtest>(
        plugins_->games, PlayPaths{options_.disc, data, options_.game, program / "data/saves"});
    pace_ = std::make_unique<FramePace>(window_, data / "window.json");
    viewport_ = std::make_unique<Viewport>(graphics_->device());
    display_ = std::make_unique<StageDisplay>(*viewport_);
    editor_ = std::make_unique<Editor>(
        *loader_, actorModels_, playtest_->chosenGame(),
        firstProject(program, unnamedProject(data)),
        PiecePaths{program / "data/pieces.json", data / "pieces"}, data / "pictures",
        [this](const std::string& key, const stagekit::JointAnimation& animation) {
            viewport_->setAnimation(key, animation);
        });
    editor_->document().plugins().setDefaults(program / "plugins");
    editor_->document().plugins().setSources(data / "plugins.json");
    editor_->document().files().setShaderCheck([this](std::string_view text) {
        const stagekit::IModBuilder* mods = playtest_->chosenGame().mods();
        return mods != nullptr ? shaderProblem(mods->shaderCode(text)) : std::string();
    });
    live_ = std::make_unique<LiveStage>(*editor_, playtest_->link());
    playtest_->setProject(editor_->document().project().playFolder());
    editor_->document().useGame(playtest_->chosenGame());
    liveMod_ = std::make_unique<LiveMod>(*editor_, *playtest_, *live_);
    ui_ = std::make_unique<Ui>(
        window_, graphics_->device(), *editor_, *playtest_, *live_, *liveMod_, *recent_, *pace_,
        program / "ui",
        std::map<std::string, std::filesystem::path>{{kPiecePictures, data / "pieces"},
                                                     {kAssetPictures, data / "pictures"}},
        data / "shaders", data / "interface");
    input_ = std::make_unique<ViewInput>(window_, *editor_);
    ui_->session().tellProblems();
    for (const stagekit::InstalledPlugin& plugin : plugins_->plugins) {
        if (const std::string problem = stagekit::notUsed(plugin); !problem.empty()) {
            ui_->feed().say("Not used: " + problem, true);
        }
    }
    if (options_.asksProject()) {
        ui_->session().askForProject();
    }
    if (!projectProblem_.empty()) {
        ui_->feed().say(projectProblem_, true);
    }
}

level::Project Window::firstProject(const std::filesystem::path& program,
                                    const std::filesystem::path& unnamed) {
    const std::filesystem::path shapes = program / "data/shapes";
    const StageLight light = level::readFirstLight(program / "data/skies.json");
    if (!options_.projects.empty()) {
        return level::Project(options_.projects, shapes, light);
    }
    try {
        level::Project project(unnamed, shapes, light);
        (void)readProjectEdits(project.root());
        return project;
    } catch (const std::exception& error) {
        projectProblem_ = error.what();
    }
    return level::Project(freeName(unnamed), shapes, light);
}

Window::~Window() {
    loader_.reset();
    graphics_->device().waitIdle();
    viewport_.reset();
    ui_.reset();
    liveMod_.reset();
    live_.reset();
    editor_.reset();
    graphics_.reset();
    SDL_DestroyWindow(window_);
    SDL_Quit();
}

Area Window::area() const {
    if (const auto area = ui_->area()) {
        return *area;
    }
    int width = 1;
    int height = 1;
    SDL_GetWindowSize(window_, &width, &height);
    return {0, 0, static_cast<float>(width), static_cast<float>(height)};
}

void Window::resize() {
    int width = 0;
    int height = 0;
    SDL_GetWindowSize(window_, &width, &height);
    ui_->resize(width, height, SDL_GetWindowPixelDensity(window_));
}

void Window::handle(const SDL_Event& event) {
    stale_ = true;
    switch (event.type) {
        case SDL_EVENT_QUIT: return ui_->commands().perform(nlohmann::json{{"type", "quit"}});
        case SDL_EVENT_DROP_FILE: return attempt([&] { ui_->drop(event.drop); });
        case SDL_EVENT_WINDOW_RESIZED:
        case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: resize(); break;
        default: break;
    }
    attempt([&] { route(event); });
}

void Window::route(const SDL_Event& event) {
    if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && input_->release(event.button)) {
        return;
    }
    const bool used = !input_->busy() && ui_->handle(event);
    const bool typing = ui_->typing();
    if (event.type == SDL_EVENT_KEY_DOWN && (!used || typing)) {
        ui_->runShortcut(event.key);
    } else if (!used && !typing) {
        input_->handle(event, area());
    }
}

void Window::attempt(const std::function<void()>& action) {
    try {
        action();
    } catch (const std::exception& error) {
        showFailure(error.what());
    }
}

void Window::receive() {
    for (LoadEvent& event : loader_->takeEvents()) {
        stale_ = true;
        attempt([&] { receive(std::move(event)); });
    }
    editor_->lookAround();
}

void Window::receive(LoadEvent event) {
    display_->show(event);
    const Overloaded handler{
        [&](StageList&) { openFirstStage(); },
        [&](ClipImported& clip) { openClip(clip); },
        [&](SourceMade& made) { openSource(made); },
        [&](OwnBlendReady& blend) {
            ui_->feed().say("Edit in Blender and the change shows up here");
            attempt([&] { openBlender(blend.file); });
        },
        [&](SoundCopied& copied) { openSound(copied); },
        [&](FileConverted& made) {
            std::string text = "Made " + made.file.filename().string();
            for (const std::string& lost : made.lost) {
                text += (&lost == &made.lost.front() ? ", without " : ", ") + lost;
            }
            ui_->feed().say(text);
        },
        [&](SoundMade& made) {
            if (!made.problem.empty()) {
                showFailure(made.name + ": " + made.problem);
            }
        },
        [&](ArrivalList& list) { sendArrivals(ui_->feed(), list); },
        [&](LoadFailed& failure) { showFailure(failure.message); },
        [&](StageFinished&) { finishStage(); },
        [](auto&) {},
    };
    std::visit(handler, event);
    editor_->receive(std::move(event));
}

void Window::openFirstStage() {
    if (options_.create) {
        editor_->create();
    } else if (!options_.stage.empty()) {
        editor_->open(options_.stage);
    } else if (!options_.asksProject() && editor_->openLast()) {
        ui_->feed().setLoading(true);
    }
}

void Window::openClip(const ClipImported& clip) {
    if (!clip.blend.empty()) {
        ui_->feed().say("Edit in Blender and the change shows up here");
        attempt([&] { openBlender(clip.blend); });
    }
}

void Window::openSource(const SourceMade& made) {
    ui_->feed().say("Save the file and the change shows up here");
    attempt([&] {
        if (made.picture.empty()) {
            openBlender(made.path);
        } else {
            openPicture(made.path);
        }
    });
}

void Window::openSound(const SoundCopied& copied) {
    ui_->feed().say("Save the file and the change shows up here");
    attempt([&] { openFolder((copied.project / copied.edit.source).parent_path()); });
}

void Window::showFailure(const std::string& message) {
    failed_ = true;
    SDL_Log("%s", message.c_str());
    ui_->feed().say(message, true);
}

void Window::finishStage() {
    if (!loaded_ && options_.hour) {
        editor_->navigator().setHour(*options_.hour);
    }
    loaded_ = true;
    ui_->feed().setLoading(false);
}

void Window::draw(const Frame& frame) {
    const SceneView& scene = editor_->view();
    const ScenePainter& painter = editor_->painter();
    const CameraView camera = editor_->navigator().camera().view(area().aspect());
    const std::vector<const Object*> near = scene.near(camera);
    const std::vector<InstanceGroup> groups = painter.groups(near, editor_->selection().ids());
    const std::vector<Instance> markers = painter.markers(near);
    std::vector<Instance> handles = painter.outline(editor_->selection().ids());
    const std::vector<Instance> gizmo = editor_->pointerTool().instances();
    const std::vector<Instance> wires =
        painter.wires(editor_->connections(), editor_->selection().ids());
    handles.insert(handles.end(), wires.begin(), wires.end());
    handles.insert(handles.end(), gizmo.begin(), gizmo.end());
    const float density = SDL_GetWindowPixelDensity(window_);
    const Area view = area();
    const Area pixels{
        view.x * density, view.y * density,
        std::min(view.width * density, static_cast<float>(frame.width) - view.x * density),
        std::min(view.height * density, static_cast<float>(frame.height) - view.y * density)};
    viewport_->draw(frame, {.camera = camera,
                            .area = pixels,
                            .lighting = &scene.lighting(near),
                            .place = scene.placeLight(near, editor_->navigator().hour()),
                            .hour = editor_->navigator().hour(),
                            .seconds = seconds_,
                            .groups = groups,
                            .markers = markers,
                            .handles = handles,
                            .effects = editor_->effects().instances(),
                            .rooms = scene.shownRooms(),
                            .shift = [&](unsigned room) { return scene.rooms().shift(room); },
                            .mainRoom = scene.rooms().current(),
                            .solids = scene.solids(),
                            .outside = !scene.showsAsset()});
    ui_->draw(frame);
}

void Window::present() {
    if (!graphics_->present([this](const Frame& frame) { draw(frame); })) {
        SDL_Delay(kIdleWait);
    }
    pace_->wait();
}

bool Window::buildEffects() {
    MaterialEffects& effects = viewport_->materialEffects();
    const bool building = effects.update();
    if (const std::string problem = effects.takeProblem(); !problem.empty()) {
        ui_->feed().say(problem + ". The last effect that worked stays");
    }
    return building;
}

void Window::checkFiles() {
    if (const Uint64 now = SDL_GetTicksNS(); now >= nextFileCheck_) {
        nextFileCheck_ = now + kFileCheck;
        attempt([&] { editor_->document().watchFiles(); });
        attempt([&] { viewport_->materialEffects().set(editor_->document().materialEffects()); });
    }
}

bool Window::update() {
    SDL_Event event;
    const bool idle = !stale_ && !ui_->stale();
    if (idle && SDL_WaitEventTimeout(&event, ui_->listening() ? kListeningWait : kIdleWait)) {
        handle(event);
        lastUpdate_ = SDL_GetTicksNS();
    }
    while (SDL_PollEvent(&event)) {
        handle(event);
    }
    receive();
    checkFiles();
    attempt([&] { editor_->document().applyPacks(); });
    attempt([&] { playtest_->update(); });
    attempt([&] { live_->update(); });
    attempt([&] { liveMod_->update(); });
    const Uint64 now = SDL_GetTicksNS();
    const auto passed = static_cast<float>(now - lastUpdate_);
    lastUpdate_ = now;
    const float seconds = std::min(passed / static_cast<float>(SDL_NS_PER_SECOND), kMaxStep);
    if (!options_.hidden()) {
        seconds_ += seconds;
    }
    editor_->navigator().enterSelected();
    Camera& camera = editor_->navigator().camera();
    const FlyInput fly = ui_->typing() ? FlyInput{} : input_->fly();
    camera.fly(fly, seconds);
    const bool previews = editor_->preview().update(seconds);
    const bool effects = editor_->effects().update(seconds);
    const bool moves = editor_->movePreview().update(seconds);
    attempt([&] { ui_->tick(seconds); });
    const bool building = buildEffects();
    bool working = false;
    attempt([&] { working = editor_->pointerTool().update(seconds); });
    const bool changed = stale_ || ui_->stale();
    stale_ = fly.moving() || camera.gliding() || viewport_->animated() || working || previews ||
             effects || moves || building || playtest_->link().connected();
    return changed || stale_;
}

void Window::run() {
    while (!ui_->session().quitting()) {
        if (update()) {
            present();
        }
    }
}

void Window::waitForStage() {
    while (!loaded_ && !failed_ && !options_.asksProject()) {
        update();
    }
}

void Window::finishLoading() {
    for (receive(); loader_->busy(); receive()) {
        SDL_Delay(1);
    }
}

}  // namespace stageforge
