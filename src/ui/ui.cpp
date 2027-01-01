#include "ui/ui.hpp"

#include <creact/creact_sdl.h>
#include <creact_stratus/creact_stratus.h>
#include <creact/modules/browser_layout.hpp>
#include <creact/modules/svg_raster.hpp>

#include <array>
#include <cstdint>
#include <utility>

#include "render/gpu.hpp"
#include "stagekit/utility/error.hpp"
#include "ui/desktop.hpp"
#include "ui/menus.hpp"

namespace stageforge {
namespace {

constexpr std::uint64_t kScriptMemory = 512ULL * 1024 * 1024;

}  // namespace

Ui::Ui(SDL_Window* window, stratus::Device& device, Editor& editor, Playtest& playtest,
       LiveStage& live, LiveWorld& liveWorld, LiveMod& liveMod, RecentProjects& recent,
       Modules& modules, ProjectLock& lock, FramePace& pace, ViewQuality& quality,
       const std::filesystem::path& interface, const UiAssets::Folders& pictures,
       const std::filesystem::path& shaders, const std::filesystem::path& storage,
       Recovery& recovery)
    : window_(window),
      editor_(editor),
      assets_(interface, pictures),
      feed_([this](const std::string& event) { host_->pushEvent(event); }),
      commands_([this](const std::string& problem) { feed_.say(problem, true); }),
      pages_(commands_, feed_),
      picker_(window),
      scriptCheck_(editor.document().script(), editor.document().files()),
      session_(editor, playtest, liveMod, feed_, recent, modules, lock, recovery),
      playtest_(playtest),
      pace_(pace) {
    showMenus();
    addTopics(playtest, live, liveWorld, pace, quality, recovery);
    const std::u8string cache = shaders.u8string();
    creact_stratus::configure({.shaderCacheDirectory = {cache.begin(), cache.end()}});
    openHost(device, interface, storage);
}

void Ui::addTopics(Playtest& playtest, LiveStage& live, LiveWorld& liveWorld, FramePace& pace,
                   ViewQuality& quality, const Recovery& recovery) {
    commands_.add("ready", [this](const nlohmann::json&) { session_.start(); });
    commands_.add("ui/fatal-error", [this](const nlohmann::json& in) {
        SDL_Log("interface: %s", in.dump().c_str());
        typing_ = false;
        runWaiting();
    });
    commands_.add("typingFinished", [this](const nlohmann::json&) { runWaiting(); });
    addProjects(ports_, editor_, playtest, session_);
    addRecovery(ports_, session_, recovery);
    addView(ports_, editor_, pace, quality, area_);
    addObjects(ports_, editor_);
    addStages(ports_, editor_, session_);
    addWorld(ports_, editor_);
    addAreas(ports_, editor_);
    addMap(ports_, editor_);
    addMarkers(ports_, editor_);
    addViewMarkers(ports_, editor_, area_);
    addViewThings(ports_, editor_, area_);
    addLayers(ports_, editor_);
    addWorldAssets(ports_, editor_);
    addOutline(ports_, editor_, area_);
    addBuilding(ports_, editor_);
    addPieces(ports_, editor_);
    addAnimations(ports_, editor_);
    addModels(ports_, editor_);
    addPaint(ports_, editor_);
    addSounds(ports_, editor_, player_);
    addTalks(ports_, editor_);
    addCutscenes(ports_, editor_, live);
    addMoves(ports_, editor_);
    addProjectParts(ports_, editor_);
    addPlugins(ports_, editor_);
    addScripts(ports_, editor_, playtest);
    addScriptCheck(ports_, scriptCheck_);
    addShaders(ports_, editor_);
    addFiles(ports_, editor_);
    addPacks(ports_, editor_);
    addPrefabs(ports_, editor_);
    addPlay(ports_, editor_, playtest, live, session_);
    addOtherMods(ports_, editor_, playtest, live);
    addSaves(ports_, playtest.saves());
    addOptions(ports_, playtest);
    addLive(ports_, playtest, live, liveWorld);
    addFlowRun(ports_, editor_, playtest);
    addVersions(ports_, editor_, playtest, session_);
    addTests(ports_, editor_, playtest);
    feed_.watch([this] { return shortcutsMessage(menus_); });
    if (menuBar_ == nullptr) {
        feed_.watch([this] { return menusMessage(menus_); });
    }
}

std::string Ui::shownGame() const {
    return session_.asking() ? std::string() : playtest_.chosenGame().id();
}

void Ui::showMenus() {
    menuGame_ = shownGame();
    menus_ = makeMenus(editor_, playtest_, session_, pace_);
    menuBar_.reset();
    menuBar_ = makeMenuBar(window_, menus_, [this](const MenuItem& item) { run(item); });
}

void Ui::drop(const SDL_DropEvent& event) {
    if (!picker_.take(event) && event.type == SDL_EVENT_DROP_FILE) {
        dropFile(ports_, editor_, event.data);
    }
}

void Ui::openHost(stratus::Device& device, const std::filesystem::path& interface,
                  const std::filesystem::path& storage) {
    creact_stratus_register();
    creact::Host::CreateInfo info;
    info.nativeWindow = window_;
    info.nativeDevice = &device;
    info.backend = CREACT_RENDER_BACKEND_EXTERNAL;
    SDL_GetWindowSize(window_, &info.logicalWidth, &info.logicalHeight);
    info.deviceScale = SDL_GetWindowPixelDensity(window_);
    info.assetsRoot = interface.string();
    const std::u8string kept = storage.u8string();
    info.storageDir = {kept.begin(), kept.end()};
    info.assetSource = &assets_;
    info.router = this;
    info.availableModules = {creact::browserLayout(), creact::svgRaster()};
    info.jsMemoryLimitBytes = kScriptMemory;
    info.conventions.colorScheme = CREACT_COLOR_SCHEME_DARK;
    readLanguages(info.conventions);
    host_ = std::make_unique<creact::Host>(std::move(info));
    if (!host_->ok()) {
        stagekit::fail("interface: {}", host_->lastError());
    }
    connectClipboard(*host_);
    host_->setCursorSink([](creact_cursor shape) { creact_sdl_set_cursor(shape); });
    host_->setTextInputSink([this](bool active, float x, float y, float w, float h, float) {
        setTyping(active, {static_cast<int>(x), static_cast<int>(y), static_cast<int>(w),
                           static_cast<int>(h)});
    });
}

void Ui::setTyping(bool active, const SDL_Rect& area) {
    typing_ = active;
    if (active) {
        SDL_SetTextInputArea(window_, &area, 0);
        SDL_StartTextInput(window_);
    } else {
        SDL_StopTextInput(window_);
    }
}

void Ui::runShortcut(const SDL_KeyboardEvent& key) {
    const MenuItem* item = findShortcut(menus_, key);
    if (item != nullptr && (!typing_ || item->shortcut->whileTyping)) {
        run(*item);
    }
}

void Ui::run(const MenuItem& item) {
    afterTyping([this, item] {
        if (item.isEnabled()) {
            commands_.perform(item.command);
        }
    });
}

void Ui::afterTyping(std::function<void()> action) {
    if (!typing_) {
        return action();
    }
    waiting_.push_back(std::move(action));
    if (waiting_.size() == 1) {
        feed_.send({{"type", "finishTyping"}});
    }
}

void Ui::runWaiting() {
    for (const auto& action : std::exchange(waiting_, {})) {
        action();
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
    if (menuGame_ != shownGame()) {
        showMenus();
    }
    feed_.sync();
    host_->tick(seconds);
}

void Ui::draw(const Frame& frame) {
    creact_stratus::Target target{frame.target, kColorFormat};
    host_->renderInto(frame.commands, &target, static_cast<int>(frame.width),
                      static_cast<int>(frame.height));
}

}  // namespace stageforge
