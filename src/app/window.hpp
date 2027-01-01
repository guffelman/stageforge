#pragma once

#include <SDL3/SDL.h>

#include <cstddef>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "app/options.hpp"
#include "app/quiet_time.hpp"
#include "app/stage_display.hpp"
#include "app/view_clock.hpp"
#include "app/view_input.hpp"
#include "editor/editor.hpp"
#include "editor/live_mod.hpp"
#include "editor/live_stage.hpp"
#include "editor/live_world.hpp"
#include "editor/recovery.hpp"
#include "play/playtest.hpp"
#include "project/modules.hpp"
#include "project/project_lock.hpp"
#include "project/recent_projects.hpp"
#include "render/frame_pace.hpp"
#include "render/graphics.hpp"
#include "render/viewport.hpp"
#include "scene/instance.hpp"
#include "scene/level.hpp"
#include "scene/view_quality.hpp"
#include "stagekit/plugin/plugin_store.hpp"
#include "ui/ui.hpp"
#include "world/world_painter.hpp"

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
    [[nodiscard]] bool isStill() const { return clock_.isDone(); }
    void setArrivals(Uint64 nanoseconds, std::size_t bytesAtOnce) {
        arrivalTime_ = nanoseconds;
        loader_->worlds().setMostAtOnce(bytesAtOnce);
    }
    void showInterface(bool shows) { showsInterface_ = shows; }
    void present();

private:
    struct ViewMarks {
        stagekit::Vec3 eye;
        float yaw = 0;
        float pitch = 0;
        float lens = 0;
        Area area;
        Quality quality = kUsualQuality;
        int scale = 0;
        ShownMarks shown;
        std::optional<stagekit::Vec3> player;
        unsigned stands = 0;
        bool operator==(const ViewMarks&) const = default;
    };
    struct Arrived {
        unsigned viewport = 0;
        unsigned world = 0;
        unsigned models = 0;
        bool operator==(const Arrived&) const = default;
    };

    void resize();
    void useQuality();
    void useSpeed();
    void watchCover(const SDL_Event& event);
    [[nodiscard]] int waitTime() const;
    [[nodiscard]] ViewMarks viewMarks() const;
    [[nodiscard]] Arrived arrived() const;
    [[nodiscard]] WorldLook worldLook() const;
    [[nodiscard]] bool hasNewLive();
    void drawView(const Frame& frame);
    void route(const SDL_Event& event);
    void attempt(const std::function<void()>& action);
    void checkFiles();
    [[nodiscard]] bool buildEffects();
    void receive();
    void receive(LoadEvent event);
    [[nodiscard]] level::Project firstProject(const std::filesystem::path& program,
                                              const std::filesystem::path& unnamed);
    void startWith(const StageList& list);
    void openFirstStage();
    void openClip(const ClipImported& clip);
    void openSource(const SourceMade& made);
    void openSound(const SoundCopied& copied);
    void showFailure(const std::string& message);
    void finishStage();

    Options options_;
    SDL_Window* window_ = nullptr;
    std::unique_ptr<Graphics> graphics_;
    ActorModels actorModels_;
    std::unique_ptr<RecentProjects> recent_;
    std::unique_ptr<Modules> modules_;
    std::unique_ptr<ProjectLock> lock_;
    std::shared_ptr<const stagekit::Loaded> plugins_;
    std::unique_ptr<Loader> loader_;
    Uint64 arrivalTime_ = 6 * SDL_NS_PER_MS;
    WorldPainting painting_;
    LivePainting livePainting_;
    bool showsInterface_ = true;
    std::unique_ptr<Editor> editor_;
    std::unique_ptr<Recovery> recovery_;
    std::unique_ptr<Playtest> playtest_;
    std::unique_ptr<LiveStage> live_;
    std::unique_ptr<LiveWorld> liveWorld_;
    std::unique_ptr<LiveMod> liveMod_;
    std::unique_ptr<FramePace> pace_;
    std::unique_ptr<ViewQuality> quality_;
    std::optional<Quality> used_;
    std::unique_ptr<Ui> ui_;
    std::unique_ptr<ViewInput> input_;
    std::unique_ptr<Viewport> viewport_;
    std::unique_ptr<StageDisplay> display_;
    QuietTime quiet_;
    std::string projectProblem_;
    std::filesystem::path worldFolder_;
    GpuTexture view_;
    std::uint32_t viewWidth_ = 0;
    std::uint32_t viewHeight_ = 0;
    ViewClock clock_;
    ViewMarks seen_;
    Arrived arrived_;
    float seconds_ = 0;
    Uint64 lastUpdate_ = SDL_GetTicksNS();
    Uint64 nextFileCheck_ = 0;
    bool viewStale_ = true;
    bool atFullSpeed_ = false;
    bool covered_ = false;
    bool started_ = false;
    bool loaded_ = false;
    bool failed_ = false;
};

}  // namespace stageforge
