#pragma once

#include <cstddef>
#include <functional>
#include <map>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>

#include "ui/commands.hpp"
#include "ui/ui_feed.hpp"

namespace stageforge {

struct PagedList {
    std::function<unsigned()> revision;
    std::function<std::size_t(const nlohmann::json& query)> search;
    std::function<nlohmann::json(std::size_t row)> row;
    std::function<void(std::size_t from, std::size_t to)> look;
    std::function<void()> whileShown;
    std::function<void()> closed;
};

class Pages {
public:
    static constexpr std::size_t kMostRows = 400;

    Pages(Commands& commands, UiFeed& feed);

    void offer(const std::string& name, PagedList list) {
        lists_.insert_or_assign(name, Shown{std::move(list), {}, {}, 0, false});
    }

private:
    struct Window {
        nlohmann::json query;
        std::size_t from = 0;
        std::size_t count = 0;
    };
    struct Shown {
        PagedList list;
        std::optional<Window> window;
        std::optional<unsigned> searched;
        std::size_t total = 0;
        bool stale = false;
    };

    void ask(const nlohmann::json& in);
    void close(Shown& shown);
    void send(const std::string& name, Shown& shown);

    UiFeed& feed_;
    std::map<std::string, Shown> lists_;
};

}  // namespace stageforge
