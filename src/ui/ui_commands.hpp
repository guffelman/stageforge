#pragma once

#include <SDL3/SDL.h>

#include <functional>
#include <map>
#include <nlohmann/json_fwd.hpp>
#include <optional>
#include <string>
#include <string_view>

#include "editor/editor.hpp"
#include "play/playtest.hpp"
#include "render/frame.hpp"
#include "ui/ui_feed.hpp"

namespace stageforge {

class UiCommands {
public:
    UiCommands(SDL_Window* window, Editor& editor, Playtest& playtest, UiFeed& feed);
    UiCommands(const UiCommands&) = delete;
    UiCommands& operator=(const UiCommands&) = delete;

    void run(std::string_view text);
    void perform(const nlohmann::json& in);
    void drop(const SDL_DropEvent& event);

    [[nodiscard]] std::optional<Area> area() const { return area_; }
    [[nodiscard]] bool quitting() const { return quitting_; }

private:
    using Action = std::function<void(const nlohmann::json&)>;

    void attempt(const std::function<void()>& action);
    void addStageActions();
    void addViewActions();
    void addEditActions();
    void addExitActions();
    void addPieceActions();
    void addLandActions();
    void addSkyActions();
    void addAnimationActions();
    void addScriptActions();
    void addPlayActions();
    void addLeaveActions();
    [[nodiscard]] bool mayLeave(const nlohmann::json& in);
    void followExit(const nlohmann::json& in);
    void addActor(const std::string& name);
    void saveMod();
    void play();
    void chooseGame();

    SDL_Window* window_;
    Editor& editor_;
    Playtest& playtest_;
    UiFeed& feed_;
    std::map<std::string, Action, std::less<>> actions_;
    std::optional<Area> area_;
    bool playAfterPick_ = false;
    bool quitting_ = false;
};

}  // namespace stageforge
