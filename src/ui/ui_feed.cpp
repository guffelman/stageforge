#include "ui/ui_feed.hpp"

namespace stageforge {

using nlohmann::json;

std::string UiFeed::toText(const json& event) {
    return event.dump(-1, ' ', false, json::error_handler_t::replace);
}

void UiFeed::watch(Make make) {
    topics_.push_back([this, make = std::move(make), sent = std::string()](bool fresh) mutable {
        if (std::string text = toText(make()); fresh || text != sent) {
            sent = std::move(text);
            push_(sent);
        }
    });
}

void UiFeed::always(std::function<void()> action) {
    topics_.push_back([action = std::move(action)](bool) { action(); });
}

void UiFeed::start() {
    started_ = true;
    fresh_ = true;
    for (const json& message : std::exchange(early_, {})) {
        send(message);
    }
}

void UiFeed::sync() {
    if (!started_) {
        return;
    }
    const bool fresh = std::exchange(fresh_, false);
    for (const auto& topic : topics_) {
        topic(fresh);
    }
}

void UiFeed::say(const std::string& message, bool failed) {
    const json event{{"type", "message"}, {"text", message}, {"failed", failed}};
    if (started_) {
        send(event);
    } else {
        early_.push_back(event);
    }
}

void UiFeed::show(std::string_view tab) { send({{"type", "show"}, {"tab", tab}}); }

void UiFeed::place(std::string_view tab) { send({{"type", "place"}, {"tab", tab}}); }

void UiFeed::setLoading(bool active) { send({{"type", "loading"}, {"active", active}}); }

void UiFeed::confirm(const json& command, std::string_view reason) {
    send({{"type", "confirm"}, {"command", command}, {"reason", reason}});
}

}  // namespace stageforge
