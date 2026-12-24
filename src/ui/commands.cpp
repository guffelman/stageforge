#include "ui/commands.hpp"

#include <nlohmann/json.hpp>
#include <utility>

#include "stagekit/utility/error.hpp"

namespace stageforge {

using nlohmann::json;

void Commands::add(const std::string& name, Action action) {
    if (!actions_.emplace(name, std::move(action)).second) {
        stagekit::fail("two commands are called {}", name);
    }
}

void Commands::attempt(const std::function<void()>& action) {
    try {
        action();
    } catch (const std::exception& error) {
        report_(error.what());
    }
}

void Commands::run(std::string_view text) {
    attempt([&] { perform(json::parse(text)); });
}

void Commands::perform(const json& in) {
    attempt([&] {
        const auto type = in.at("type").get<std::string>();
        const auto action = actions_.find(type);
        if (action == actions_.end()) {
            stagekit::fail("there is no command called {}", type);
        }
        action->second(in);
    });
}

}  // namespace stageforge
