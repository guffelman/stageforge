#include "app/headless_run.hpp"

#include <iostream>

#include "app/window.hpp"
#include "editor/start_game.hpp"
#include "render/gpu.hpp"
#include "render/read_pixels.hpp"

namespace stageforge {
namespace {

constexpr int kPlayPoll = 50;
constexpr int kSettleFrames = 30;
constexpr int kHoverFrames = 80;
constexpr int kFramePause = 5;
constexpr float kSettleStep = 0.016F;

}  // namespace

int HeadlessRun::run() {
    window_.waitForStage();
    if (options_.exportMod) {
        return exportMod();
    }
    if (options_.play) {
        return play();
    }
    shoot();
    return 0;
}

void HeadlessRun::applyOptions() {
    Editor& editor = window_.editor();
    Navigator& navigator = editor.navigator();
    navigator.showSolids(options_.solids);
    if (options_.layer) {
        navigator.showLayer(options_.layer);
    }
    for (const auto& [id, object] : editor.scene().objects()) {
        if (object.name == options_.select && editor.view().shows(object)) {
            navigator.reveal(id);
            navigator.frameSelected();
            break;
        }
    }
    if (options_.eye) {
        const auto& [x, y, z, yaw, pitch] = *options_.eye;
        navigator.camera().place({x, y, z}, yaw, pitch);
    }
}

int HeadlessRun::exportMod() {
    window_.finishLoading();
    Document& document = window_.editor().document();
    document.save(window_.playtest().framework());
    std::cout << document.modFolder().string() << '\n';
    return window_.failed() ? 1 : 0;
}

int HeadlessRun::play() {
    applyOptions();
    window_.finishLoading();
    Playtest& playtest = window_.playtest();
    startGame(window_.editor(), playtest);
    const GameProcess& game = playtest.game();
    bool playing = false;
    std::size_t printed = 0;
    while (game.state() != GameProcess::State::Stopped) {
        SDL_Delay(kPlayPoll);
        playtest.update();
        if (!playing && game.state() == GameProcess::State::Playing) {
            playing = true;
            std::cout << "playing " << window_.editor().scene().stage() << std::endl;
        }
        for (; printed < game.problems().size(); ++printed) {
            std::cout << game.problems()[printed] << std::endl;
        }
    }
    return game.problems().empty() ? 0 : 1;
}

void HeadlessRun::shoot() {
    applyOptions();
    window_.editor().handles().setTool(options_.tool);
    window_.finishLoading();
    SDL_GPUDevice* device = window_.device();
    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(window_.sdl(), &width, &height);
    const auto columns = static_cast<Uint32>(width);
    const auto rows = static_cast<Uint32>(height);
    const SDL_GPUTextureFormat format = SDL_GetGPUSwapchainTextureFormat(device, window_.sdl());
    const auto target =
        renderTarget(device, format, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET, columns, rows);
    const int frames = options_.hover ? kHoverFrames : kSettleFrames;
    for (int frame = 0; frame < frames; ++frame) {
        window_.ui().tick(kSettleStep);
        SDL_GPUCommandBuffer* commands = SDL_AcquireGPUCommandBuffer(device);
        window_.draw({commands, target.get(), columns, rows});
        SDL_SubmitGPUCommandBuffer(commands);
        if (frame == 0 && options_.hover) {
            const auto& [x, y] = *options_.hover;
            SDL_Event moved{};
            moved.type = SDL_EVENT_MOUSE_MOTION;
            moved.motion.windowID = SDL_GetWindowID(window_.sdl());
            moved.motion.x = x;
            moved.motion.y = y;
            window_.handle(moved);
        }
        SDL_Delay(kFramePause);
    }
    const bool bgra = format == SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM;
    readPixels(device, target.get(), width, height, bgra).savePng(options_.shot);
}

}  // namespace stageforge
