#include "app/window.hpp"

#include <algorithm>
#include <utility>

#include "scene/light_json.hpp"
#include "stagekit/utility/error.hpp"
#include "ui/open_file.hpp"
#include "utility/overloaded.hpp"

namespace stageforge {
namespace {

constexpr int kIdleWait = 250;
constexpr float kMaxStep = 0.05F;
constexpr SDL_GPUShaderFormat kFormats = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_MSL;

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
    device_ = SDL_CreateGPUDevice(kFormats, false, nullptr);
    check(device_ != nullptr);
    check(SDL_ClaimWindowForGPUDevice(device_, window_));
    const std::filesystem::path program = SDL_GetBasePath();
    actorModels_ = ActorModels::read(program / "data/actor_models.json");
    loader_ = std::make_unique<Loader>(options_.disc, actorModels_, [] {
        SDL_Event event{};
        event.type = SDL_EVENT_USER;
        SDL_PushEvent(&event);
    });
    const auto data = options_.data.empty() ? dataFolder() : options_.data;
    playtest_ = std::make_unique<Playtest>(builtInFrameworks(),
                                           PlayPaths{options_.disc, data, options_.game});
    viewport_ =
        std::make_unique<Viewport>(device_, SDL_GetGPUSwapchainTextureFormat(device_, window_));
    editor_ = std::make_unique<Editor>(
        *loader_, actorModels_,
        Projects(options_.projects, program / "data/shapes",
                 readFirstLight(program / "data/skies.json")),
        PiecePaths{program / "data/pieces.json", data / "pieces"},
        [this](const std::string& key, const stagekit::JointAnimation& animation) {
            viewport_->setAnimation(key, animation);
        });
    editor_->navigator().setHour(options_.hour);
    ui_ = std::make_unique<Ui>(window_, device_, *editor_, *playtest_, program / "ui",
                               data / "pieces");
    input_ = std::make_unique<ViewInput>(window_, *editor_);
    if (const std::string& problem = editor_->shelf().library().problem(); !problem.empty()) {
        ui_->feed().say(problem, true);
    }
}

Window::~Window() {
    loader_.reset();
    SDL_WaitForGPUIdle(device_);
    viewport_.reset();
    ui_.reset();
    editor_.reset();
    SDL_ReleaseWindowFromGPUDevice(device_, window_);
    SDL_DestroyGPUDevice(device_);
    SDL_DestroyWindow(window_);
    SDL_Quit();
}

Area Window::area() const {
    if (const auto area = ui_->commands().area()) {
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
        case SDL_EVENT_QUIT: return ui_->commands().run(R"({"type":"quit"})");
        case SDL_EVENT_DROP_FILE: return attempt([&] { ui_->commands().drop(event.drop); });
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

void Window::sendMouse(Uint32 type, float x, float y) {
    SDL_Event event{};
    event.type = type;
    if (type == SDL_EVENT_MOUSE_MOTION) {
        event.motion.windowID = SDL_GetWindowID(window_);
        event.motion.x = x;
        event.motion.y = y;
    } else {
        event.button.windowID = SDL_GetWindowID(window_);
        event.button.button = SDL_BUTTON_LEFT;
        event.button.down = type == SDL_EVENT_MOUSE_BUTTON_DOWN;
        event.button.clicks = 1;
        event.button.x = x;
        event.button.y = y;
    }
    handle(event);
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
}

void Window::receive(LoadEvent event) {
    const Overloaded handler{
        [&](StageList& list) { openFirstStage(std::move(list.names)); },
        [&](ActorList& list) { ui_->feed().setActors(std::move(list.actors)); },
        [&](Scene&) { viewport_->clear(); },
        [&](StageBuilt& built) { showCustomStage(built); },
        [&](RoomData& room) {
            viewport_->addRoom(room.room, room.mesh);
            viewport_->addSolid(room.room, room.solid);
        },
        [&](SkyData& sky) { viewport_->setSky(sky); },
        [&](ActorData& actor) { viewport_->addActor(actor); },
        [&](ClipImported& clip) { openClip(clip); },
        [&](ArrivalList& list) { ui_->feed().setArrivals(list); },
        [&](PiecePicked& picked) { viewport_->addActor(picked.shown); },
        [](PieceDrawn&) {},
        [](SkyTaken&) {},
        [](PieceMade&) {},
        [&](ModelBuilt& built) { showModel(built.model); },
        [&](LoadFailed& failure) { showFailure(failure.message); },
        [&](StageFinished&) { finishStage(); },
        [](ClipList&) {},
        [](ClipLoaded&) {},
    };
    std::visit(handler, event);
    editor_->receive(std::move(event));
}

void Window::openFirstStage(std::vector<std::string> names) {
    ui_->feed().setStages(std::move(names));
    if (options_.create) {
        editor_->create();
    } else if (!options_.stage.empty()) {
        editor_->open(options_.stage);
    }
}

void Window::showCustomStage(const StageBuilt& built) {
    if (built.scene) {
        viewport_->clear();
        viewport_->addRoom(0, {});
        customModels_.clear();
        sky_.reset();
    }
    if (built.stage->sky != sky_) {
        sky_ = built.stage->sky;
        if (sky_ != nullptr) {
            viewport_->setSky(sky_->data);
        } else {
            viewport_->clearSky();
        }
    }
    viewport_->addSolid(0, built.stage->solid);
    for (const auto& [key, model] : built.stage->models) {
        showModel(model);
    }
}

void Window::showModel(const std::shared_ptr<const CustomModel>& model) {
    auto& shown = customModels_[model->data.key];
    if (shown != model) {
        shown = model;
        viewport_->addActor(model->data);
    }
}

void Window::openClip(const ClipImported& clip) {
    if (!clip.blend.empty()) {
        ui_->feed().say("Save in Blender and the change shows up here");
        attempt([&] { openBlender(clip.blend); });
    }
}

void Window::showFailure(const std::string& message) {
    failed_ = true;
    SDL_Log("%s", message.c_str());
    ui_->feed().say(message, true);
}

void Window::finishStage() {
    loaded_ = true;
    ui_->feed().setLoading(false);
}

void Window::draw(const Frame& frame) {
    const SceneView& scene = editor_->view();
    const ScenePainter& painter = editor_->painter();
    const std::vector<InstanceGroup> groups = painter.groups(editor_->selection().ids());
    const std::vector<Instance> markers = painter.markers();
    std::vector<Instance> handles = painter.outline(editor_->selection().ids());
    const std::vector<Instance> gizmo = editor_->pointerTool().instances();
    handles.insert(handles.end(), gizmo.begin(), gizmo.end());
    const float density = SDL_GetWindowPixelDensity(window_);
    const Area view = area();
    const Area pixels{
        view.x * density, view.y * density,
        std::min(view.width * density, static_cast<float>(frame.width) - view.x * density),
        std::min(view.height * density, static_cast<float>(frame.height) - view.y * density)};
    viewport_->draw(frame, {.camera = editor_->navigator().camera().view(view.aspect()),
                            .area = pixels,
                            .lighting = &scene.lighting(),
                            .hour = editor_->navigator().hour(),
                            .seconds = seconds_,
                            .groups = groups,
                            .markers = markers,
                            .handles = handles,
                            .rooms = scene.rooms().shown(),
                            .mainRoom = scene.rooms().current(),
                            .solids = scene.solids()});
    ui_->draw(frame);
}

void Window::present() {
    Frame frame;
    frame.commands = SDL_AcquireGPUCommandBuffer(device_);
    check(frame.commands != nullptr);
    check(SDL_WaitAndAcquireGPUSwapchainTexture(frame.commands, window_, &frame.target,
                                                &frame.width, &frame.height));
    if (frame.target != nullptr) {
        draw(frame);
    }
    check(SDL_SubmitGPUCommandBuffer(frame.commands));
}

bool Window::update() {
    SDL_Event event;
    const bool idle = !stale_ && !ui_->stale();
    if (idle && SDL_WaitEventTimeout(&event, kIdleWait)) {
        handle(event);
        lastUpdate_ = SDL_GetTicksNS();
    }
    while (SDL_PollEvent(&event)) {
        handle(event);
    }
    receive();
    attempt([&] { editor_->document().watchFiles(); });
    attempt([&] { playtest_->update(); });
    const Uint64 now = SDL_GetTicksNS();
    const auto passed = static_cast<float>(now - lastUpdate_);
    lastUpdate_ = now;
    const float seconds = std::min(passed / static_cast<float>(SDL_NS_PER_SECOND), kMaxStep);
    if (!options_.hidden()) {
        seconds_ += seconds;
    }
    Camera& camera = editor_->navigator().camera();
    const FlyInput fly = ui_->typing() ? FlyInput{} : input_->fly();
    camera.fly(fly, seconds);
    attempt([&] { ui_->tick(seconds); });
    bool working = false;
    attempt([&] { working = editor_->pointerTool().update(seconds); });
    const bool changed = stale_ || ui_->stale();
    stale_ = fly.moving() || camera.gliding() || viewport_->animated() || working;
    return changed || stale_;
}

void Window::run() {
    while (!ui_->commands().quitting()) {
        if (update()) {
            present();
        }
    }
}

void Window::waitForStage() {
    while (!loaded_ && !failed_) {
        update();
    }
}

void Window::finishLoading() {
    while (loader_->busy()) {
        receive();
        SDL_Delay(1);
    }
}

}  // namespace stageforge
