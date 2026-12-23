#pragma once

#include <SDL3/SDL.h>

#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "app/options.hpp"
#include "editor/editor.hpp"
#include "play/playtest.hpp"
#include "render/viewport.hpp"
#include "ui/ui.hpp"

namespace stageforge {

class Window {
public:
    explicit Window(Options options);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    void run();
    void waitForStage();
    void finishLoading();
    void handle(const SDL_Event& event);
    void sendMouse(Uint32 type, float x, float y);
    void draw(const Frame& frame);

    [[nodiscard]] Editor& editor() { return *editor_; }
    [[nodiscard]] Playtest& playtest() { return *playtest_; }
    [[nodiscard]] Ui& ui() { return *ui_; }
    [[nodiscard]] SDL_Window* sdl() const { return window_; }
    [[nodiscard]] SDL_GPUDevice* device() const { return device_; }
    [[nodiscard]] Area area() const;
    [[nodiscard]] bool failed() const { return failed_; }

private:
    void handleKey(const SDL_KeyboardEvent& key);
    void handlePointer(const SDL_Event& event);
    void attempt(const std::function<void()>& action);
    void receive();
    void receive(LoadEvent event);
    void openFirstStage(std::vector<std::string> names);
    void showCustomStage(const StageBuilt& built);
    void openClip(const ClipImported& clip);
    void showFailure(const std::string& message);
    void finishStage();
    [[nodiscard]] FlyInput flyInput() const;
    [[nodiscard]] Pointer pointerAt(float x, float y) const;
    bool update();
    void present();

    Options options_;
    SDL_Window* window_ = nullptr;
    SDL_GPUDevice* device_ = nullptr;
    ActorModels actorModels_;
    std::unique_ptr<Loader> loader_;
    std::unique_ptr<Editor> editor_;
    std::unique_ptr<Playtest> playtest_;
    std::unique_ptr<Ui> ui_;
    std::unique_ptr<Viewport> viewport_;
    std::map<std::string, std::shared_ptr<const CustomModel>> customModels_;
    float seconds_ = 0;
    Uint64 lastUpdate_ = SDL_GetTicksNS();
    bool running_ = true;
    bool looking_ = false;
    bool stale_ = true;
    bool loaded_ = false;
    bool failed_ = false;
};

}  // namespace stageforge
