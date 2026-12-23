#pragma once

#include <filesystem>
#include <future>
#include <ios>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "play/framework.hpp"

namespace stageforge {

class GameProcess {
public:
    enum class State { Stopped, Starting, Playing, Stopping };

    void start(const IFramework& framework, Launch next);
    void stop();
    void update();

    [[nodiscard]] State state() const { return state_; }
    [[nodiscard]] const std::vector<std::string>& problems() const { return problems_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    void launch();
    void readLog();
    void setState(State state);
    void addProblem(const std::string& text);

    const IFramework* framework_ = nullptr;
    std::optional<Launch> next_;
    std::filesystem::path log_;
    std::streamoff read_ = 0;
    std::string partial_;
    std::vector<std::string> problems_;
    State state_ = State::Stopped;
    unsigned revision_ = 0;
    std::unique_ptr<stagekit::Process> process_;
    // Uses process_ until it is done, so it has to be destroyed first.
    std::future<void> stopping_;
};

}  // namespace stageforge
