#pragma once

#include <functional>
#include <map>
#include <nlohmann/json_fwd.hpp>
#include <string>
#include <string_view>

namespace stageforge {

class Commands {
public:
    using Action = std::function<void(const nlohmann::json&)>;
    using Report = std::function<void(const std::string&)>;

    explicit Commands(Report report) : report_(std::move(report)) {}

    void add(const std::string& name, Action action);
    void run(std::string_view text);
    void perform(const nlohmann::json& in);

private:
    void attempt(const std::function<void()>& action);

    Report report_;
    std::map<std::string, Action, std::less<>> actions_;
};

}  // namespace stageforge
