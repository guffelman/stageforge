#include "ui/ui_feed.hpp"

#include <nlohmann/json.hpp>

#include "scene/scripts.hpp"
#include "ui/ui_messages.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

std::string toText(const json& event) {
    return event.dump(-1, ' ', false, json::error_handler_t::replace);
}

template <typename Value>
bool update(std::optional<Value>& sent, const Value& now) {
    if (sent == now) {
        return false;
    }
    sent = now;
    return true;
}

}  // namespace

void UiFeed::push(const json& event) { push_(toText(event)); }

void UiFeed::pushIfNew(std::string& sent, const json& event) {
    if (std::string text = toText(event); text != sent) {
        sent = std::move(text);
        push_(sent);
    }
}

void UiFeed::start() {
    started_ = true;
    sent_ = {};
    sendStages();
    sendActors();
}

void UiFeed::setStages(std::vector<std::string> names) {
    stages_ = std::move(names);
    sendStages();
}

void UiFeed::setActors(std::vector<ActorEntry> actors) {
    actors_ = std::move(actors);
    sendActors();
}

void UiFeed::setArrivals(const ArrivalList& list) { push(arrivalsMessage(list)); }

void UiFeed::setLoading(bool active) { push({{"type", "loading"}, {"active", active}}); }

void UiFeed::say(const std::string& message, bool failed) {
    push({{"type", "message"}, {"text", message}, {"failed", failed}});
}

void UiFeed::show(const std::string& tab) { push({{"type", "show"}, {"tab", tab}}); }

void UiFeed::confirm(const json& command) { push({{"type", "confirm"}, {"command", command}}); }

void UiFeed::sendStages() {
    push({{"type", "stages"},
          {"names", stages_},
          {"own", editor_.document().projects().customStages()}});
}

void UiFeed::sendActors() { push(actorsMessage(actors_)); }

void UiFeed::sendScripts() {
    push({{"type", "scripts"}, {"names", scriptsIn(editor_.document().folder())}});
}

void UiFeed::sendPlay() {
    push(playMessage(playtest_));
    const std::vector<std::string>& problems = playtest_.game().problems();
    if (problems.size() > shownProblems_) {
        say(problems.back(), true);
    }
    shownProblems_ = problems.size();
}

void UiFeed::sync() {
    if (!started_) {
        return;
    }
    if (update(sent_.pieces, editor_.shelf().revision())) {
        push(piecesMessage(editor_.shelf()));
    }
    if (update(sent_.play, playtest_.revision())) {
        sendPlay();
    }
    syncScene();
    syncClips();
    pushIfNew(sent_.state, stateMessage(editor_));
    if (menus_ != nullptr) {
        pushIfNew(sent_.menus, menusMessage(*menus_));
    }
}

void UiFeed::syncScene() {
    const Document& document = editor_.document();
    const std::pair revision(document.revision(), editor_.view().revision());
    if (!document.previewing() && update(sent_.revision, revision)) {
        pushIfNew(sent_.scene, sceneMessage(editor_));
    }
    if (sent_.stage != editor_.scene().stage()) {
        sent_.stage = editor_.scene().stage();
        sendScripts();
    }
}

void UiFeed::syncClips() {
    Animations& animations = editor_.document().animations();
    if (const ActorModel* model = editor_.selection().model()) {
        animations.listClips(*model);
    }
    const std::string key = editor_.selection().modelKey();
    if (update(sent_.clips, std::pair(animations.revision(), key))) {
        push(clipsMessage(animations, key));
    }
}

}  // namespace stageforge
