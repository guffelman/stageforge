#include "app/window.hpp"

#include <algorithm>
#include <utility>

#include "stagekit/utility/error.hpp"
#include "ui/open_file.hpp"
#include "utility/overloaded.hpp"

namespace stageforge {
namespace {

constexpr int kIdleWait = 250;
constexpr float kMaxStep = 0.05F;
constexpr SDL_GPUShaderFormat kFormats = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_MSL;
constexpr SDL_Keymod kCommand = SDL_KMOD_CTRL | SDL_KMOD_GUI;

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
        *loader_, actorModels_, Projects(options_.projects, program / "data/ground.glb"),
        [this](const std::string& key, const stagekit::JointAnimation& animation) {
            viewport_->setAnimation(key, animation);
        });
    editor_->navigator().setHour(options_.hour);
    ui_ = std::make_unique<Ui>(window_, device_, *editor_, *playtest_, program / "ui");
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
    if (const auto area = ui_->area()) {
        return *area;
    }
    int width = 1;
    int height = 1;
    SDL_GetWindowSize(window_, &width, &height);
    return {0, 0, static_cast<float>(width), static_cast<float>(height)};
}

Pointer Window::pointerAt(float x, float y) const {
    const Area view = area();
    return {editor_->navigator().camera().ray((x - view.x) / view.width * 2 - 1,
                                              1 - (y - view.y) / view.height * 2, view.aspect()),
            (SDL_GetModState() & kCommand) != 0};
}

FlyInput Window::flyInput() const {
    const SDL_Keymod held = SDL_GetModState();
    if (ui_->typing() || (held & kCommand) != 0) {
        return {};
    }
    const bool* keys = SDL_GetKeyboardState(nullptr);
    const auto axis = [&](SDL_Scancode more, SDL_Scancode less) {
        return static_cast<float>(keys[more]) - static_cast<float>(keys[less]);
    };
    return {axis(SDL_SCANCODE_W, SDL_SCANCODE_S), axis(SDL_SCANCODE_D, SDL_SCANCODE_A),
            axis(SDL_SCANCODE_E, SDL_SCANCODE_Q), (held & SDL_KMOD_SHIFT) != 0};
}

void Window::handleKey(const SDL_KeyboardEvent& key) {
    const bool command = (key.mod & kCommand) != 0;
    const bool shift = (key.mod & SDL_KMOD_SHIFT) != 0;
    if (command && shift && key.key == SDLK_Z) {
        editor_->document().redo();
    } else if (command && key.key == SDLK_Z) {
        editor_->document().undo();
    } else if (command && key.key == SDLK_S) {
        ui_->save();
    } else if (command && key.key == SDLK_D) {
        editor_->tools().duplicate();
    } else if (command && key.key == SDLK_C) {
        editor_->tools().copy();
    } else if (command && key.key == SDLK_V) {
        editor_->tools().paste();
    } else if (shift && key.key == SDLK_F5) {
        playtest_->stop();
    } else if (key.key == SDLK_F5) {
        ui_->play();
    } else if (key.key == SDLK_END || key.key == SDLK_G) {
        editor_->tools().dropToGround();
    } else if (key.key == SDLK_DELETE || key.key == SDLK_BACKSPACE) {
        editor_->tools().remove();
    } else if (key.key == SDLK_F) {
        editor_->navigator().frameSelected();
    } else if (key.key == SDLK_B) {
        editor_->navigator().showSolids(!editor_->view().solids());
    } else if (key.key == SDLK_1) {
        editor_->handles().setTool(Tool::Move);
    } else if (key.key == SDLK_2) {
        editor_->handles().setTool(Tool::Turn);
    } else if (key.key == SDLK_3) {
        editor_->handles().setTool(Tool::Scale);
    } else if (key.key == SDLK_ESCAPE) {
        editor_->selection().clear();
    }
}

void Window::handlePointer(const SDL_Event& event) {
    Camera& camera = editor_->navigator().camera();
    Handles& handles = editor_->handles();
    if (event.type == SDL_EVENT_MOUSE_MOTION) {
        if (looking_) {
            camera.look(event.motion.xrel, event.motion.yrel);
        } else if (handles.dragging()) {
            handles.drag(pointerAt(event.motion.x, event.motion.y));
        } else {
            handles.hover(pointerAt(event.motion.x, event.motion.y));
        }
    } else if (event.type == SDL_EVENT_MOUSE_WHEEL) {
        if (looking_) {
            camera.changeSpeed(event.wheel.y);
        } else {
            camera.dolly(event.wheel.y);
        }
    } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
        if (event.button.button == SDL_BUTTON_LEFT) {
            handles.press(pointerAt(event.button.x, event.button.y));
        } else {
            looking_ = true;
            SDL_SetWindowRelativeMouseMode(window_, true);
        }
    }
}

void Window::handle(const SDL_Event& event) {
    stale_ = true;
    if (event.type == SDL_EVENT_QUIT) {
        running_ = editor_->document().unsaved() && !ui_->quitting();
        if (running_) {
            ui_->confirmQuit();
        }
    } else if (event.type == SDL_EVENT_WINDOW_RESIZED ||
               event.type == SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED) {
        int width = 0;
        int height = 0;
        SDL_GetWindowSize(window_, &width, &height);
        ui_->resize(width, height, SDL_GetWindowPixelDensity(window_));
    }
    if (event.type == SDL_EVENT_DROP_FILE) {
        attempt([&] { ui_->drop(event.drop); });
        return;
    }
    if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        editor_->handles().release();
        if (looking_ && event.button.button != SDL_BUTTON_LEFT) {
            looking_ = false;
            SDL_SetWindowRelativeMouseMode(window_, false);
            return;
        }
    }
    const bool busy = looking_ || editor_->handles().dragging();
    if ((!busy && ui_->handle(event)) || ui_->typing()) {
        return;
    }
    if (event.type == SDL_EVENT_KEY_DOWN) {
        attempt([&] { handleKey(event.key); });
    } else {
        handlePointer(event);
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
        [&](ActorList& list) { ui_->setActors(std::move(list.actors)); },
        [&](Scene&) { viewport_->clear(); },
        [&](StageBuilt& built) { showCustomStage(built); },
        [&](RoomData& room) {
            viewport_->addRoom(room.room, room.mesh);
            viewport_->addSolid(room.room, room.solid);
        },
        [&](SkyData& sky) { viewport_->setSky(sky); },
        [&](ActorData& actor) { viewport_->addActor(actor); },
        [&](ClipImported& clip) { openClip(clip); },
        [&](ArrivalList& list) { ui_->setArrivals(list); },
        [&](LoadFailed& failure) { showFailure(failure.message); },
        [&](StageFinished&) { finishStage(); },
        [](ClipList&) {},
        [](ClipLoaded&) {},
    };
    std::visit(handler, event);
    editor_->receive(std::move(event));
}

void Window::openFirstStage(std::vector<std::string> names) {
    ui_->setStages(std::move(names));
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
    }
    viewport_->addSolid(0, built.stage->solid);
    for (const auto& [key, model] : built.stage->models) {
        auto& shown = customModels_[key];
        if (shown != model) {
            shown = model;
            viewport_->addActor(model->data);
        }
    }
}

void Window::openClip(const ClipImported& clip) {
    if (!clip.blend.empty()) {
        ui_->say("Save in Blender and the change shows up here");
        attempt([&] { openBlender(clip.blend); });
    }
}

void Window::showFailure(const std::string& message) {
    failed_ = true;
    SDL_Log("%s", message.c_str());
    ui_->say(message, true);
}

void Window::finishStage() {
    loaded_ = true;
    ui_->setLoading(false);
}

void Window::draw(const Frame& frame) {
    const SceneView& scene = editor_->view();
    const std::vector<InstanceGroup> groups = scene.groups(editor_->selection().id());
    const std::vector<Instance> markers = scene.markers();
    std::vector<Instance> handles = scene.outline(editor_->selection().id());
    const std::vector<Instance> gizmo = editor_->handles().instances();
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
    editor_->document().watchFiles();
    attempt([&] { playtest_->update(); });
    const Uint64 now = SDL_GetTicksNS();
    const auto passed = static_cast<float>(now - lastUpdate_);
    lastUpdate_ = now;
    const float seconds = std::min(passed / static_cast<float>(SDL_NS_PER_SECOND), kMaxStep);
    if (!options_.hidden()) {
        seconds_ += seconds;
    }
    Camera& camera = editor_->navigator().camera();
    const FlyInput fly = flyInput();
    camera.fly(fly, seconds);
    ui_->tick(seconds);
    const bool changed = stale_ || ui_->stale();
    stale_ = fly.moving() || camera.gliding() || viewport_->animated();
    return changed || stale_;
}

void Window::run() {
    while (running_) {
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
