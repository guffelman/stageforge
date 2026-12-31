#pragma once

#include <chrono>
#include <functional>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace stageforge {

class UiFeed {
public:
    using Push = std::function<void(const std::string&)>;
    using Make = std::function<nlohmann::json()>;

    explicit UiFeed(Push push) : push_(std::move(push)) {}

    void watch(Make make);
    void watchSlowly(Make make);
    template <typename Revision>
    void watch(Revision revision, Make make) {
        topics_.push_back([this, revision, make = std::move(make),
                           sent = std::optional<decltype(revision())>()](bool fresh) mutable {
            if (auto now = revision(); fresh || sent != now) {
                sent = std::move(now);
                send(make());
            }
        });
    }
    void always(std::function<void()> action);

    void start();
    void sync();

    void send(const nlohmann::json& event) { push_(toText(event)); }
    void say(const std::string& message, bool failed = false);
    void show(std::string_view tab);
    void place(std::string_view tab);
    void setLoading(bool active);
    void confirm(const nlohmann::json& command, std::string_view reason);

private:
    using Clock = std::chrono::steady_clock;

    [[nodiscard]] static std::string toText(const nlohmann::json& event);
    void follow(Make make, Clock::duration pause);

    Push push_;
    std::vector<nlohmann::json> early_;
    std::vector<std::function<void(bool fresh)>> topics_;
    bool started_ = false;
    bool fresh_ = false;
};

}  // namespace stageforge
