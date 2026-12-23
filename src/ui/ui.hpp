#pragma once

#include <SDL3/SDL.h>
#include <creact/creact.hpp>

#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include "platform/menu_bar.hpp"
#include "render/frame.hpp"
#include "ui/ui_assets.hpp"
#include "ui/ui_commands.hpp"
#include "ui/ui_feed.hpp"

namespace stageforge {

class Ui final : public creact::IBridgeRouter {
public:
    Ui(SDL_Window* window, SDL_GPUDevice* device, Editor& editor, Playtest& playtest,
       const std::filesystem::path& interface, const std::filesystem::path& pictures);

    void onDispatch(std::string_view text) override { commands_.run(text); }
    void onQuery(std::string name, std::string payload,
                 std::function<void(bool, std::string)> done) override;

    void resize(int width, int height, float scale) { host_->resize(width, height, scale); }
    [[nodiscard]] bool handle(const SDL_Event& event);
    void runShortcut(const SDL_KeyboardEvent& key);
    void tick(float seconds);
    void draw(const Frame& frame);

    [[nodiscard]] UiFeed& feed() { return feed_; }
    [[nodiscard]] UiCommands& commands() { return commands_; }
    [[nodiscard]] bool typing() const { return typing_; }
    [[nodiscard]] bool stale() const { return host_->needsRedraw(); }

private:
    void openHost(SDL_GPUDevice* device, const std::filesystem::path& interface);
    void setTyping(bool active, const SDL_Rect& area);
    void run(const MenuItem& item);

    SDL_Window* window_;
    UiAssets assets_;
    std::unique_ptr<creact::Host> host_;
    UiFeed feed_;
    UiCommands commands_;
    std::vector<Menu> menus_;
    std::unique_ptr<IMenuBar> menuBar_;
    bool typing_ = false;
};

}  // namespace stageforge
