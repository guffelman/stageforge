#pragma once

#include <SDL3/SDL.h>
#include <creact/creact.hpp>

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "platform/menu_bar.hpp"
#include "render/frame.hpp"
#include "ui/topics/topics.hpp"
#include "ui/ui_assets.hpp"
#include "ui/ui_feed.hpp"

namespace stageforge {

class Ui final : public creact::IBridgeRouter {
public:
    Ui(SDL_Window* window, stratus::Device& device, Editor& editor, Playtest& playtest,
       LiveStage& live, LiveWorld& liveWorld, LiveMod& liveMod, RecentProjects& recent,
       Modules& modules, ProjectLock& lock, FramePace& pace, ViewQuality& quality,
       const std::filesystem::path& interface, const UiAssets::Folders& pictures,
       const std::filesystem::path& shaders, const std::filesystem::path& storage,
       Recovery& recovery);

    void onDispatch(std::string_view text) override { commands_.run(text); }
    void onQuery(std::string name, std::string payload,
                 std::function<void(bool, std::string)> done) override;

    void resize(int width, int height, float scale) { host_->resize(width, height, scale); }
    [[nodiscard]] bool handle(const SDL_Event& event);
    void runShortcut(const SDL_KeyboardEvent& key);
    void afterTyping(std::function<void()> action);
    void tick(float seconds);
    void draw(const Frame& frame);
    void drop(const SDL_DropEvent& event);

    [[nodiscard]] UiFeed& feed() { return feed_; }
    [[nodiscard]] Commands& commands() { return commands_; }
    [[nodiscard]] Session& session() { return session_; }
    [[nodiscard]] std::optional<Area> area() const { return area_; }
    [[nodiscard]] bool typing() const { return typing_; }
    [[nodiscard]] bool listening() const { return player_.position().has_value(); }
    [[nodiscard]] bool stale() const { return host_->needsRedraw(); }

private:
    void addTopics(Playtest& playtest, LiveStage& live, LiveWorld& liveWorld, FramePace& pace,
                   ViewQuality& quality, const Recovery& recovery);
    void openHost(stratus::Device& device, const std::filesystem::path& interface,
                  const std::filesystem::path& storage);
    void setTyping(bool active, const SDL_Rect& area);
    void run(const MenuItem& item);
    void runWaiting();
    void showMenus();
    [[nodiscard]] std::string shownGame() const;

    SDL_Window* window_;
    Editor& editor_;
    UiAssets assets_;
    std::unique_ptr<creact::Host> host_;
    UiFeed feed_;
    Commands commands_;
    Pages pages_;
    FilePicker picker_;
    SoundPlayer player_;
    ScriptCheck scriptCheck_;
    UiPorts ports_{commands_, feed_, picker_, pages_};
    Session session_;
    std::optional<Area> area_;
    const Playtest& playtest_;
    const FramePace& pace_;
    std::string menuGame_;
    std::vector<Menu> menus_;
    std::unique_ptr<IMenuBar> menuBar_;
    bool typing_ = false;
    std::vector<std::function<void()>> waiting_;
};

}  // namespace stageforge
