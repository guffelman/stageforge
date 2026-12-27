#include "play/game_process.hpp"

#include <algorithm>
#include <chrono>
#include <format>
#include <fstream>
#include <iterator>
#include <utility>

#include "stagekit/link/game_link.hpp"

namespace stageforge {
namespace {

constexpr std::size_t kMaxProblems = 20;

}  // namespace

void GameProcess::start(const stagekit::IFramework& framework, stagekit::Launch next) {
    stop();
    framework_ = &framework;
    next_ = std::move(next);
    if (state_ == State::Stopped) {
        launch();
    }
}

void GameProcess::stop() {
    next_.reset();
    if (running()) {
        setState(State::Stopping);
        stopping_ = std::async(std::launch::async, [game = process_.get()] { game->stop(); });
    }
}

void GameProcess::update() {
    if (state_ == State::Stopping) {
        if (stopping_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
            return;
        }
        stopping_.get();
        process_.reset();
        setState(State::Stopped);
        if (next_) {
            launch();
        }
    } else if (process_) {
        const auto code = process_->exitCode();
        readLog();
        readCrash();
        if (code) {
            process_.reset();
            setState(State::Stopped);
            if (*code != 0 && !crashed_) {
                addProblem(std::format("The game stopped by itself with code {}, its log is {}",
                                       *code, log_.string()));
            }
        }
    }
}

void GameProcess::launch() {
    const stagekit::Launch launch = *std::exchange(next_, std::nullopt);
    problems_.clear();
    partial_.clear();
    read_ = 0;
    std::filesystem::create_directories(launch.home);
    stagekit::Command command = framework_->prepare(launch);
    home_ = launch.home;
    log_ = home_ / "game.log";
    link_ = launch.link;
    started_ = std::filesystem::file_time_type::clock::now();
    crashed_ = false;
    command.output = log_;
    process_ = std::make_unique<stagekit::Process>(command);
    setState(State::Starting);
}

void GameProcess::readLog() {
    std::ifstream stream(log_, std::ios::binary);
    stream.seekg(read_);
    const std::string more{std::istreambuf_iterator<char>(stream),
                           std::istreambuf_iterator<char>()};
    read_ += static_cast<std::streamoff>(more.size());
    partial_ += more;
    std::size_t from = 0;
    for (std::size_t end = partial_.find('\n'); end != std::string::npos;
         end = partial_.find('\n', from)) {
        std::string_view line = std::string_view(partial_).substr(from, end - from);
        if (line.ends_with('\r')) {
            line.remove_suffix(1);
        }
        if (const auto problem = framework_->findProblem(line)) {
            addProblem(*problem);
        }
        if (!line.empty()) {
            lines_.push_back(framework_->readLogLine(line));
        }
        from = end + 1;
    }
    partial_.erase(0, from);
}

void GameProcess::readCrash() {
    if (crashed_) {
        return;
    }
    if (const auto crash = framework_->findCrash(home_, started_)) {
        crashed_ = true;
        const std::string text = framework_->explainCrash(*crash, link_->doing());
        addProblem(text);
        lines_.push_back({.level = stagekit::LogLine::Level::Error,
                          .text = std::format("{}, the report is {}", text, crash->file.string())});
    }
}

void GameProcess::noteArrival() {
    if (state_ == State::Starting) {
        setState(State::Playing);
    }
}

void GameProcess::setState(State state) {
    state_ = state;
    ++revision_;
}

void GameProcess::addProblem(const std::string& text) {
    if (problems_.size() < kMaxProblems && std::ranges::find(problems_, text) == problems_.end()) {
        problems_.push_back(text);
        ++revision_;
    }
}

}  // namespace stageforge
