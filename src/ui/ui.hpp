#pragma once

#include <SDL3/SDL.h>
#include <creact/creact.hpp>

#include <filesystem>
#include <map>
#include <memory>
#include <nlohmann/json_fwd.hpp>
#include <string>

#include "editor/editor.hpp"
#include "play/playtest.hpp"
#include "render/viewport.hpp"

namespace stageforge {

class Ui : public creact::IBridgeRouter {
public:
    Ui(SDL_Window* window, SDL_GPUDevice* device, Editor& editor, Playtest& playtest,
       const std::filesystem::path& assets);

    void onDispatch(std::string_view json) override;
    void onQuery(std::string name, std::string payload,
                 std::function<void(bool, std::string)> done) override;

    void resize(int width, int height, float scale) { host_->resize(width, height, scale); }
    [[nodiscard]] bool handle(const SDL_Event& event);
    void tick(float seconds);
    void draw(const Frame& frame);
    [[nodiscard]] bool typing() const { return typing_; }
    [[nodiscard]] bool stale() const { return host_->needsRedraw(); }

    void setStages(std::vector<std::string> names);
    void setActors(std::vector<ActorEntry> actors);
    void setArrivals(const ArrivalList& list);
    void drop(const SDL_DropEvent& event);
    void save();
    void confirmQuit();
    [[nodiscard]] bool quitting() const { return quitting_; }
    void play();
    void setLoading(bool active);
    [[nodiscard]] std::optional<Area> area() const { return area_; }
    void say(const std::string& message, bool failed = false);

private:
    using Action = std::function<void(const nlohmann::json&)>;

    struct Sent {
        std::optional<unsigned> play;
        std::optional<std::pair<unsigned, unsigned>> revision;
        std::optional<std::pair<unsigned, std::string>> clips;
        std::string stage;
        std::string scene;
        std::string state;
    };

    void addStageActions();
    void addViewActions();
    void addEditActions();
    void addExitActions();
    void addAnimationActions();
    void addScriptActions();
    void addPlayActions();
    void addLeaveActions();
    void addActor(const std::string& name);
    void chooseGame();
    [[nodiscard]] std::string selectedKey() const;
    void push(const nlohmann::json& event);
    void sync();
    void sendStages();
    void sendActors();
    void sendScripts();
    void sendPlay();

    SDL_Window* window_;
    Editor& editor_;
    Playtest& playtest_;
    std::unique_ptr<creact::Host> host_;
    std::map<std::string, Action, std::less<>> actions_;
    std::vector<std::string> stages_;
    std::vector<ActorEntry> actors_;
    std::optional<Area> area_;
    Sent sent_;
    std::size_t shownProblems_ = 0;
    bool ready_ = false;
    bool typing_ = false;
    bool playAfterPick_ = false;
    bool quitting_ = false;
};

}  // namespace stageforge
