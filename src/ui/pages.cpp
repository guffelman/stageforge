#include "ui/pages.hpp"

#include <algorithm>
#include <utility>

namespace stageforge {

using nlohmann::json;

Pages::Pages(Commands& commands, UiFeed& feed) : feed_(feed) {
    commands.add("page", [this](const json& in) { ask(in); });
    commands.add("closePage",
                 [this](const json& in) { close(lists_.at(in.at("list").get<std::string>())); });
    feed.always([this] {
        for (auto& [name, shown] : lists_) {
            if (shown.window && shown.list.whileShown) {
                shown.list.whileShown();
            }
            if (shown.window && (shown.stale || shown.searched != shown.list.revision())) {
                send(name, shown);
            }
        }
    });
}

void Pages::ask(const json& in) {
    Shown& shown = lists_.at(in.at("list").get<std::string>());
    Window next{in.at("query"), in.at("from").get<std::size_t>(),
                std::min(in.at("count").get<std::size_t>(), kMostRows)};
    if (!shown.window || shown.window->query != next.query) {
        shown.searched.reset();
    }
    shown.window = std::move(next);
    shown.stale = true;
}

void Pages::close(Shown& shown) {
    if (std::exchange(shown.window, std::nullopt) && shown.list.closed) {
        shown.list.closed();
    }
}

void Pages::send(const std::string& name, Shown& shown) {
    const auto& [query, from, count] = *shown.window;
    if (const unsigned now = shown.list.revision(); shown.searched != now) {
        shown.searched = now;
        shown.total = shown.list.search(query);
    }
    shown.stale = false;
    json rows = json::array();
    const std::size_t to = std::min(from + count, shown.total);
    if (shown.list.look && from < to) {
        shown.list.look(from, to);
    }
    for (std::size_t row = from; row < to; ++row) {
        rows.push_back(shown.list.row(row));
    }
    feed_.send({{"type", "page"},
                {"list", name},
                {"total", shown.total},
                {"from", from},
                {"rows", std::move(rows)}});
}

}  // namespace stageforge
