#pragma once

#include <SDL3/SDL.h>

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "app/options.hpp"
#include "app/stage_display.hpp"
#include "app/view_input.hpp"
#include "editor/editor.hpp"
#include "editor/live_mod.hpp"
#include "editor/live_stage.hpp"
#include "play/playtest.hpp"
#include "project/recent_projects.hpp"
#include "render/frame_pace.hpp"
#include "render/graphics.hpp"
#include "render/viewport.hpp"
#include "scene/level.hpp"
#include "stagekit/plugin/plugin_store.hpp"
#include "ui/ui.hpp"

namespace stageforge {

class Window {
public:
    explicit Window(Options options);
    ~Window();
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    void run();
    bool update();
    void waitForStage();
    void finishLoading();
    void handle(const SDL_Event& event);
    void draw(const Frame& frame);

    [[nodiscard]] Editor& editor() { return *editor_; }
    [[nodiscard]] Playtest& playtest() { return *playtest_; }
    [[nodiscard]] LiveStage& live() { return *live_; }
    [[nodiscard]] LiveMod& liveMod() { return *liveMod_; }
    [[nodiscard]] Ui& ui() { return *ui_; }
    [[nodiscard]] SDL_Window* sdl() const { return window_; }
    [[nodiscard]] Graphics& graphics() { return *graphics_; }
    [[nodiscard]] Area area() const;
    [[nodiscard]] bool failed() const { return failed_; }

private:
    void resize();
    void route(const SDL_Event& event);
    void attempt(const std::function<void()>& action);
    void checkFiles();
    [[nodiscard]] bool buildEffects();
    void receive();
    void receive(LoadEvent event);
    [[nodiscard]] level::Project firstProject(const std::filesystem::path& program,
                                              const std::filesystem::path& unnamed);
    void openFirstStage();
    void openClip(const ClipImported& clip);
    void openSource(const SourceMade& made);
    void openSound(const SoundCopied& copied);
    void showFailure(const std::string& message);
    void finishStage();
    void present();

    Options options_;
    SDL_Window* window_ = nullptr;
    std::unique_ptr<Graphics> graphics_;
    ActorModels actorModels_;
    std::unique_ptr<RecentProjects> recent_;
    std::shared_ptr<const stagekit::Loaded> plugins_;
    std::unique_ptr<Loader> loader_;
    std::unique_ptr<Editor> editor_;
    std::unique_ptr<Playtest> playtest_;
    std::unique_ptr<LiveStage> live_;
    std::unique_ptr<LiveMod> liveMod_;
    std::unique_ptr<FramePace> pace_;
    std::unique_ptr<Ui> ui_;
    std::unique_ptr<ViewInput> input_;
    std::unique_ptr<Viewport> viewport_;
    std::unique_ptr<StageDisplay> display_;
    std::string projectProblem_;
    float seconds_ = 0;
    Uint64 lastUpdate_ = SDL_GetTicksNS();
    Uint64 nextFileCheck_ = 0;
    bool stale_ = true;
    bool loaded_ = false;
    bool failed_ = false;
};

}  // namespace stageforge
