#include "app/window.hpp"

#include <algorithm>
#include <cmath>
#include <format>
#include <iostream>
#include <nlohmann/json.hpp>
#include <utility>

#include "app/world_frame.hpp"
#include "courage/level/light_json.hpp"
#include "editor/project_module.hpp"
#include "platform/full_speed.hpp"
#include "platform/shader_check.hpp"
#include "project/project_links.hpp"
#include "render/gpu.hpp"
#include "scene/level.hpp"
#include "scene/place.hpp"
#include "stagekit/import/blender.hpp"
#include "stagekit/utility/error.hpp"
#include "ui/open_file.hpp"
#include "utility/overloaded.hpp"

namespace stageforge {
namespace {

constexpr int kIdleWait = 250;
constexpr int kMovingWait = 8;
constexpr Uint64 kFileCheck = SDL_MS_TO_NS(250);
constexpr int kListeningWait = 50;
constexpr float kMaxStep = 0.05F;

void check(bool ok) {
    if (!ok) {
        stagekit::fail("{}", SDL_GetError());
    }
}

void wake() {
    SDL_Event event{};
    event.type = SDL_EVENT_USER;
    SDL_PushEvent(&event);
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

std::filesystem::path freeName(const std::filesystem::path& wanted, ProjectLock& lock) {
    std::filesystem::path out = wanted;
    for (int number = 2; std::filesystem::exists(out) || !lock.tryTake(out); ++number) {
        out = wanted;
        out += std::format(" {}", number);
    }
    return out;
}

std::string unusedPlugins(const std::vector<stagekit::InstalledPlugin>& plugins) {
    std::vector<std::string> titles;
    for (const stagekit::InstalledPlugin& plugin : plugins) {
        if (plugin.state != stagekit::PluginState::Ready) {
            titles.push_back(plugin.title.empty() ? plugin.name : plugin.title);
        }
    }
    if (titles.empty()) {
        return {};
    }
    return titles.size() == 1 ? titles.front() + " is"
                              : std::format("{} modules are", titles.size());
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
    const auto data = options_.data.empty() ? dataFolder() : options_.data;
    recent_ = std::make_unique<RecentProjects>(data / "projects.json");
    lock_ = std::make_unique<ProjectLock>(data / "locks");
    modules_ = std::make_unique<Modules>(plugins_, stagekit::installedPlugins());
    playtest_ = std::make_unique<Playtest>(
        plugins_->games,
        PlayPaths{options_.disc, data, options_.game, program / "data/saves", data / "test_photos"},
        wake);
    loader_ = std::make_unique<Loader>(playtest_->disc(), actorModels_, wake, plugins_->formats);
    pace_ = std::make_unique<FramePace>(window_, data / "window.json");
    viewport_ = std::make_unique<Viewport>(graphics_->device());
    loader_->worlds().takeBlocks(blockFormats(graphics_->device()));
    display_ = std::make_unique<StageDisplay>(*viewport_);
    editor_ = std::make_unique<Editor>(
        *loader_, actorModels_, playtest_->chosenGame(),
        firstProject(program, unnamedProject(data)),
        PiecePaths{program / "data/pieces.json", data / "pieces"}, data / "pictures",
        [this](const std::string& key, const stagekit::JointAnimation& animation) {
            viewport_->setAnimation(key, animation);
            clock_.touch(SDL_GetTicksNS());
        });
    quality_ = std::make_unique<ViewQuality>(data / "view.json");
    quality_->use(options_.quality, options_.scale);
    worldFolder_ = data.empty() ? program : data;
    useQuality();
    editor_->desk().setFolder(data / "worlds", editor_->world().limits().disk);
    editor_->desk().openSpace(data / "world-map.json");
    editor_->desk().map().setMemory(editor_->world().limits().map);
    editor_->document().plugins().setDefaults(program / "plugins");
    editor_->document().plugins().setSources(data / "plugins.json");
    editor_->document().files().setShaderCheck([this](std::string_view text) {
        const stagekit::IModBuilder* mods = playtest_->chosenGame().mods();
        return mods != nullptr ? shaderProblem(mods->shaderCode(text)) : std::string();
    });
    live_ = std::make_unique<LiveStage>(*editor_, playtest_->link());
    liveWorld_ = std::make_unique<LiveWorld>(*editor_, *playtest_);
    playtest_->setProject(editor_->document().project().playFolder());
    if (const std::string module = moduleOf(editor_->document().project());
        playtest_->hasGame(module) && playtest_->chosenGame().id() != module) {
        playtest_->chooseGame(module);
    }
    editor_->document().useGame(playtest_->chosenGame());
    liveMod_ = std::make_unique<LiveMod>(*editor_, *playtest_, *live_);
    recovery_ = std::make_unique<Recovery>(*editor_, data / "unsaved");
    if (!options_.hidden()) {
        recovery_->open();
    }
    ui_ = std::make_unique<Ui>(
        window_, graphics_->device(), *editor_, *playtest_, *live_, *liveWorld_, *liveMod_,
        *recent_, *modules_, *lock_, *pace_, *quality_, program / "ui",
        std::map<std::string, std::filesystem::path>{{kPiecePictures, data / "pieces"},
                                                     {kAssetPictures, data / "pictures"},
                                                     {kWorldPictures, data / "worlds"},
                                                     {kTestPhotos, data / "test_photos"}},
        data / "shaders", data / "interface", *recovery_);
    input_ = std::make_unique<ViewInput>(window_, *editor_);
    ui_->session().tellProblems();
    if (options_.asksProject()) {
        ui_->session().askForProject();
    } else if (options_.opensProject()) {
        ui_->session().requireModule();
    }
    if (const std::string unused = unusedPlugins(plugins_->plugins);
        !unused.empty() && !ui_->session().asking()) {
        ui_->feed().say(unused + " not used, the Plugins tab says why", true);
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
        level::Project project(options_.projects, shapes, light);
        lock_->open(project.root(), [] {});
        return project;
    }
    try {
        level::Project project(unnamed, shapes, light);
        lock_->open(project.root(), [&] {
            refuseLinks(project);
            (void)readProjectEdits(project.root());
            (void)ProjectFiles(project.root(), playtest_->chosenGame());
        });
        return project;
    } catch (const std::exception& error) {
        projectProblem_ = error.what();
    }
    return level::Project(freeName(unnamed, *lock_), shapes, light);
}

Window::~Window() {
    stagekit::stopBlender();
    attempt([&] { editor_->document().finishBuilds(); });
    loader_.reset();
    graphics_->device().waitIdle();
    viewport_.reset();
    view_ = {};
    ui_.reset();
    liveMod_.reset();
    liveWorld_.reset();
    live_.reset();
    recovery_.reset();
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

void Window::useQuality() {
    if (used_ == quality_->quality()) {
        return;
    }
    used_ = quality_->quality();
    const QualityStep& step = quality_->step();
    const ComputerMemory memory{static_cast<std::size_t>(SDL_GetSystemRAM()) << 20U,
                                graphics_->device().memoryStats().budgetBytes};
    editor_->world().setLimits(limitsFor(memory, step.memoryShare, worldFolder_));
    editor_->setQuality(step);
    clock_.setStills(step.stills);
}

void Window::resize() {
    int width = 0;
    int height = 0;
    SDL_GetWindowSize(window_, &width, &height);
    ui_->resize(width, height, SDL_GetWindowPixelDensity(window_));
    clock_.change();
}

void Window::watchCover(const SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_WINDOW_OCCLUDED:
        case SDL_EVENT_WINDOW_HIDDEN:
        case SDL_EVENT_WINDOW_MINIMIZED: covered_ = true; break;
        case SDL_EVENT_WINDOW_EXPOSED:
        case SDL_EVENT_WINDOW_SHOWN:
        case SDL_EVENT_WINDOW_RESTORED:
            covered_ = false;
            clock_.change();
            break;
        default: break;
    }
}

void Window::handle(const SDL_Event& event) {
    if (event.type == SDL_EVENT_USER) {
        return;
    }
    watchCover(event);
    quiet_.handle(event);
    switch (event.type) {
        case SDL_EVENT_QUIT:
            return ui_->afterTyping(
                [this] { ui_->commands().perform(nlohmann::json{{"type", "quit"}}); });
        case SDL_EVENT_DROP_TEXT:
        case SDL_EVENT_DROP_FILE: return attempt([&] { ui_->drop(event.drop); });
        case SDL_EVENT_WINDOW_FOCUS_GAINED: attempt([&] { ui_->session().lookAgain(); }); break;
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
        clock_.touch(SDL_GetTicksNS());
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
    const Uint64 began = SDL_GetTicksNS();
    bool hasMore = true;
    while (hasMore) {
        std::vector<LoadEvent> events = loader_->takeEvents();
        for (LoadEvent& event : events) {
            attempt([&] { receive(std::move(event)); });
        }
        hasMore = !events.empty() && SDL_GetTicksNS() - began < arrivalTime_;
    }
    editor_->lookAround();
}

void Window::receive(LoadEvent event) {
    display_->show(event);
    const Overloaded handler{
        [&](StageList& list) { startWith(list); },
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
        [&](LoadFailed& failure) {
            recovery_->stopTaking();
            showFailure(failure.message);
        },
        [&](LoadNote& note) { playtest_->note(note.message); },
        [&](StageFinished&) { finishStage(); },
        [](auto&) {},
    };
    std::visit(handler, event);
    editor_->receive(std::move(event));
}

void Window::startWith(const StageList& list) {
    if (std::exchange(started_, true)) {
        return;
    }
    attempt([&] { openFirstStage(); });
    if (!list.problem.empty()) {
        ui_->session().noteDisc(list.problem);
        showFailure(list.problem);
    }
}

void Window::openFirstStage() {
    if (options_.create) {
        editor_->create();
    } else if (!options_.stage.empty()) {
        if (const auto place = PlaceName::read(options_.stage);
            place && !playtest_->hasGame(place->game)) {
            stagekit::fail("{}", modules_->whyNoGame(place->game));
        }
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

WorldLook Window::worldLook() const {
    return {.camera = editor_->navigator().camera().view(area().aspect()),
            .hour = editor_->navigator().hour(),
            .showsMissing = editor_->view().showsMissing(),
            .shadowReach = quality_->step().shadowReach};
}

bool Window::hasNewLive() {
    return !covered_ && livePainting_.update(editor_->world(), worldLook());
}

void Window::drawView(const Frame& frame) {
    const SceneView& scene = editor_->view();
    const ScenePainter& painter = editor_->painter();
    const CameraView camera = editor_->navigator().camera().view(area().aspect());
    const std::vector<const Object*> near = scene.near(camera);
    FrameParts parts{.camera = camera,
                     .groups = painter.groups(near, editor_->selection().ids()),
                     .markers = painter.markers(near),
                     .handles = painter.outline(editor_->selection().ids()),
                     .place = scene.placeLight(near, editor_->navigator().hour())};
    const std::vector<Instance> gizmo = editor_->pointerTool().instances();
    const std::vector<Instance> wires =
        painter.wires(editor_->connections(), editor_->selection().ids());
    parts.handles.insert(parts.handles.end(), wires.begin(), wires.end());
    parts.handles.insert(parts.handles.end(), gizmo.begin(), gizmo.end());
    WaterView water;
    if (editor_->world().isOpen()) {
        addWorld(painting_.paint(editor_->world(), worldLook()), parts);
        addWorld(livePainting_.picture(), parts);
        addLayers(editor_->desk().layers(), parts);
        if (const auto& player = liveWorld_->player()) {
            parts.markers.push_back(playerBox(*player));
        }
        moveToEye(parts, editor_->navigator().camera(), area().aspect());
        const OpenPlace& place = editor_->world().place();
        water = {place.world, place.origin * kUnitsPerMeter + parts.origin};
    }
    const float density = SDL_GetWindowPixelDensity(window_);
    const Area view = area();
    const Area pixels{
        view.x * density, view.y * density,
        std::min(view.width * density, static_cast<float>(frame.width) - view.x * density),
        std::min(view.height * density, static_cast<float>(frame.height) - view.y * density)};
    viewport_->draw(frame, {.camera = parts.camera,
                            .area = pixels,
                            .lighting = &scene.lighting(near),
                            .place = std::move(parts.place),
                            .water = std::move(water),
                            .hour = editor_->navigator().hour(),
                            .seconds = seconds_,
                            .groups = parts.groups,
                            .plants = parts.plants,
                            .markers = parts.markers,
                            .ghosts = parts.ghosts,
                            .handles = parts.handles,
                            .effects = editor_->effects().instances(),
                            .rooms = scene.shownRooms(),
                            .shift = [&](unsigned room) { return scene.rooms().shift(room); },
                            .mainRoom = scene.rooms().current(),
                            .solids = scene.solids(),
                            .outside = !scene.showsAsset(),
                            .quality = quality_->step(),
                            .scale = quality_->scale(),
                            .still = clock_.still()});
    const auto drawn = [&](float size) {
        return static_cast<std::uint32_t>(
            std::lround(size * static_cast<float>(quality_->scale()) / 100));
    };
    quality_->see({drawn(pixels.width), drawn(pixels.height)});
}

void Window::draw(const Frame& frame) {
    const bool fits = viewWidth_ == frame.width && viewHeight_ == frame.height;
    if (!fits) {
        view_ = renderTarget(graphics_->device(), kColorFormat, frame.width, frame.height);
        viewWidth_ = frame.width;
        viewHeight_ = frame.height;
    }
    if (!fits || viewStale_) {
        drawView({frame.commands, view_.get(), frame.width, frame.height});
    }
    frame.commands->blit(
        {.source = view_.get(), .target = frame.target, .filter = stratus::Filter::Nearest});
    const DrawGroup group(*frame.commands, "interface");
    ui_->draw(frame);
}

void Window::present() {
    if (const Uint64 now = SDL_GetTicksNS(); clock_.due(now)) {
        const auto passed = static_cast<float>(clock_.drawn(now));
        viewStale_ = true;
        if (!options_.hidden() && clock_.still() == 0) {
            seconds_ += std::min(passed / static_cast<float>(SDL_NS_PER_SECOND), kMaxStep);
        }
    }
    if (graphics_->present([this](const Frame& frame) { draw(frame); })) {
        viewStale_ = false;
    } else {
        clock_.change();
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

void Window::useSpeed() {
    const bool follows = live_->following() || liveWorld_->following();
    if (follows != std::exchange(atFullSpeed_, follows) && !setFullSpeed(follows)) {
        std::cerr << "power saving: could not switch it " << (follows ? "off" : "on") << '\n';
    }
}

int Window::waitTime() const {
    const bool isPlaying = covered_ && playtest_->link().connected();
    const int most = ui_->listening() || isPlaying ? kListeningWait : kIdleWait;
    if (covered_) {
        return most;
    }
    if (liveWorld_->isMoving()) {
        return ui_->stale() ? 0 : clock_.rest(SDL_GetTicksNS(), kMovingWait);
    }
    return ui_->stale() ? 0 : clock_.rest(SDL_GetTicksNS(), most);
}

Window::ViewMarks Window::viewMarks() const {
    const Camera& camera = editor_->navigator().camera();
    std::optional<stagekit::Vec3> player = liveWorld_->player();
    if (player && !camera.view(area().aspect()).sees(*player, kPlayerReach)) {
        player.reset();
    }
    return {.eye = camera.eye(),
            .yaw = camera.yaw(),
            .pitch = camera.pitch(),
            .lens = camera.lens(),
            .area = area(),
            .quality = quality_->quality(),
            .scale = quality_->scale(),
            .shown = editor_->shown(),
            .player = player,
            .stands = liveWorld_->stands()};
}

Window::Arrived Window::arrived() const {
    const WorldStream& world = editor_->world();
    return {viewport_->revision(), world.revision(), world.models().revision()};
}

bool Window::update() {
    SDL_Event event;
    const int wait = waitTime();
    if (wait > 0 && SDL_WaitEventTimeout(&event, wait)) {
        handle(event);
        lastUpdate_ = SDL_GetTicksNS();
    }
    while (SDL_PollEvent(&event)) {
        handle(event);
    }
    editor_->desk().map().setQuiet(quiet_.update());
    useQuality();
    receive();
    checkFiles();
    attempt([&] { editor_->document().applyPacks(); });
    attempt([&] { playtest_->update(); });
    attempt([&] { live_->update(); });
    attempt([&] { liveWorld_->update(!covered_); });
    useSpeed();
    attempt([&] { liveMod_->update(); });
    attempt([&] { recovery_->update(); });
    const Uint64 now = SDL_GetTicksNS();
    const auto passed = static_cast<float>(now - lastUpdate_);
    lastUpdate_ = now;
    const float seconds = std::min(passed / static_cast<float>(SDL_NS_PER_SECOND), kMaxStep);
    editor_->navigator().enterSelected();
    Camera& camera = editor_->navigator().camera();
    const FlyInput fly = ui_->typing() ? FlyInput{} : input_->fly();
    camera.fly(fly, seconds);
    const bool previews = editor_->preview().update(seconds);
    const bool effects = editor_->effects().update(seconds);
    const bool moves = editor_->movePreview().update(seconds);
    if (showsInterface_) {
        attempt([&] { ui_->tick(seconds); });
    }
    const bool building = buildEffects();
    bool working = false;
    attempt([&] { working = editor_->pointerTool().update(seconds); });
    ViewMarks marks = viewMarks();
    const bool hasTurned = marks.yaw != seen_.yaw || marks.pitch != seen_.pitch;
    const bool isMoving = fly.moving() || camera.gliding() || hasTurned || marks.eye != seen_.eye;
    if (marks != seen_) {
        clock_.change();
        clock_.touch(now);
    }
    if (hasNewLive()) {
        clock_.change();
    }
    if (const Arrived newest = arrived(); newest != std::exchange(arrived_, newest)) {
        clock_.arrive();
    }
    seen_ = std::move(marks);
    clock_.setBusy(isMoving || working || previews || effects || moves || building ||
                   !viewport_->isSettled() || playtest_->link().connected());
    clock_.setAnimated(viewport_->animated());
    loader_->worlds().ease(isMoving);
    return !covered_ && (clock_.due(now) || ui_->stale());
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
