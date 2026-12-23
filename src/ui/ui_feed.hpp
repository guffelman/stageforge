#pragma once

#include <functional>
#include <nlohmann/json_fwd.hpp>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "editor/editor.hpp"
#include "platform/menu.hpp"
#include "play/playtest.hpp"

namespace stageforge {

class UiFeed {
public:
    using Push = std::function<void(const std::string&)>;

    UiFeed(Editor& editor, const Playtest& playtest, Push push)
        : editor_(editor), playtest_(playtest), push_(std::move(push)) {}

    void start();
    void sync();
    void drawMenus(const std::vector<Menu>& menus) { menus_ = &menus; }

    void setStages(std::vector<std::string> names);
    void setActors(std::vector<ActorEntry> actors);
    void setArrivals(const ArrivalList& list);
    void setLoading(bool active);
    void sendStages();
    void sendScripts();
    void say(const std::string& message, bool failed = false);
    void show(const std::string& tab);
    void confirm(const nlohmann::json& command);

    [[nodiscard]] const std::vector<ActorEntry>& actors() const { return actors_; }

private:
    struct Sent {
        std::optional<unsigned> play;
        std::optional<unsigned> pieces;
        std::optional<std::pair<unsigned, unsigned>> revision;
        std::optional<std::pair<unsigned, std::string>> clips;
        std::string stage;
        std::string scene;
        std::string state;
        std::string menus;
    };

    void push(const nlohmann::json& event);
    void pushIfNew(std::string& sent, const nlohmann::json& event);
    void sendActors();
    void sendPlay();
    void syncScene();
    void syncClips();

    Editor& editor_;
    const Playtest& playtest_;
    Push push_;
    const std::vector<Menu>* menus_ = nullptr;
    std::vector<std::string> stages_;
    std::vector<ActorEntry> actors_;
    Sent sent_;
    std::size_t shownProblems_ = 0;
    bool started_ = false;
};

}  // namespace stageforge
