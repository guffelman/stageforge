#pragma once

#include <chrono>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "editor/document.hpp"
#include "play/running_link.hpp"

namespace stageforge {

class LiveEdits {
public:
    explicit LiveEdits(RunningLink& link) : link_(link) {}

    void launched(const Document& document);
    void stopped();
    void begin(const Document& document);
    void update(const Document& document);
    void end();

    [[nodiscard]] std::size_t waiting() const { return waiting_; }
    [[nodiscard]] const std::string& refusal() const { return refusal_; }

private:
    using Clock = std::chrono::steady_clock;
    using State = std::optional<stagekit::PlacedObject>;

    struct Wish {
        State home;
        State now;
    };
    using Wishes = std::map<std::string, Wish, std::less<>>;

    struct Base {
        std::string opening;
        Wishes wishes;
        bool isLaunched = false;
    };
    struct Sent {
        unsigned ticket = 0;
        State state;
    };
    struct Entry {
        State home;
        State game;
        std::vector<Sent> sent;
        std::optional<State> refused;
        std::string refusal;
        bool isNameless = false;

        [[nodiscard]] const State& expected() const {
            return sent.empty() ? game : sent.back().state;
        }
    };

    [[nodiscard]] static Wishes wishesOf(const Document& document);
    void hear(const EditResult& result);
    void sendAll();
    void bring(const std::string& name, Entry& entry, const State& wanted);

    RunningLink& link_;
    std::optional<Base> base_;
    Wishes wanted_;
    std::map<std::string, Entry, std::less<>> entries_;
    std::map<unsigned, std::string> tickets_;
    std::optional<unsigned> compared_;
    Clock::time_point comparedAt_;
    std::size_t waiting_ = 0;
    std::string refusal_;
};

}  // namespace stageforge
