#pragma once

#include <exception>
#include <filesystem>
#include <future>
#include <ios>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "stagekit/plugin/game.hpp"

namespace stageforge {

class GameProcess {
public:
    enum class State { Stopped, Starting, Playing, Stopping };

    void start(const stagekit::IGame& game, stagekit::Launch next);
    void stop();
    void update();
    void noteArrival();
    [[nodiscard]] const stagekit::IGameLog* gameLog() const {
        return readsLog_ ? game_->log() : nullptr;
    }
    void stopReading(const std::exception& error);
    void addProblem(const std::string& text);
    [[nodiscard]] std::vector<stagekit::LogLine> takeLines() { return std::exchange(lines_, {}); }

    [[nodiscard]] bool running() const {
        return state_ == State::Starting || state_ == State::Playing;
    }
    [[nodiscard]] State state() const { return state_; }
    [[nodiscard]] long id() const { return process_ ? process_->id() : 0; }
    [[nodiscard]] const std::vector<std::string>& problems() const { return problems_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    void launch();
    void readLog();
    void addLine(std::string_view line);
    void readCrash();
    void setState(State state);

    const stagekit::IGame* game_ = nullptr;
    bool readsLog_ = true;
    std::optional<stagekit::Launch> next_;
    std::filesystem::path home_;
    std::filesystem::path log_;
    std::filesystem::file_time_type started_;
    const stagekit::GameLink* link_ = nullptr;
    bool crashed_ = false;
    std::streamoff read_ = 0;
    std::string partial_;
    std::vector<std::string> problems_;
    std::vector<stagekit::LogLine> lines_;
    State state_ = State::Stopped;
    unsigned revision_ = 0;
    std::unique_ptr<stagekit::Process> process_;
    std::future<void> stopping_;
};

}  // namespace stageforge
