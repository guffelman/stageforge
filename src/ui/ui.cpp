#include "ui/ui.hpp"

#include <creact/creact_sdl.h>
#include <creact/modules/browser_layout.hpp>
#include <creact/modules/svg_raster.hpp>

#include <array>
#include <utility>

#include "stagekit/utility/error.hpp"
#include "ui/menus.hpp"

namespace stageforge {

Ui::Ui(SDL_Window* window, SDL_GPUDevice* device, Editor& editor, Playtest& playtest,
       const std::filesystem::path& interface, const std::filesystem::path& pictures)
    : window_(window),
      assets_(interface, pictures),
      feed_(editor, playtest, [this](const std::string& event) { host_->pushEvent(event); }),
      commands_(window, editor, playtest, feed_),
      menus_(makeMenus(editor, playtest)),
      menuBar_(makeMenuBar(window, menus_, [this](const MenuItem& item) { run(item); })) {
    if (menuBar_ == nullptr) {
        feed_.drawMenus(menus_);
    }
    openHost(device, interface);
}

void Ui::openHost(SDL_GPUDevice* device, const std::filesystem::path& interface) {
    creact::Host::CreateInfo info;
    info.nativeWindow = window_;
    info.nativeDevice = device;
    info.backend = CREACT_RENDER_BACKEND_SDL3GPU;
    SDL_GetWindowSize(window_, &info.logicalWidth, &info.logicalHeight);
    info.deviceScale = SDL_GetWindowPixelDensity(window_);
    info.assetsRoot = interface.string();
    info.assetSource = &assets_;
    info.router = this;
    info.availableModules = {creact::browserLayout(), creact::svgRaster()};
    info.conventions.colorScheme = CREACT_COLOR_SCHEME_DARK;
    host_ = std::make_unique<creact::Host>(std::move(info));
    if (!host_->ok()) {
        stagekit::fail("interface: {}", host_->lastError());
    }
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
    if (item.isEnabled()) {
        commands_.perform(item.command);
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
    feed_.sync();
    host_->tick(seconds);
}

void Ui::draw(const Frame& frame) {
    host_->renderInto(frame.commands, frame.target, static_cast<int>(frame.width),
                      static_cast<int>(frame.height));
}

}  // namespace stageforge
