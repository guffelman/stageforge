#include "project/undo_log.hpp"

#include <algorithm>

namespace stageforge {
namespace {

using namespace std::chrono_literals;

constexpr auto kOneMove = 400ms;

}  // namespace

void UndoLog::add(Step step) {
    steps_.resize(done_);
    steps_.push_back(std::move(step));
    ++done_;
    last_ = nullptr;
}

void UndoLog::note() {
    for (const auto& tracker : trackers_) {
        if (!tracker->changed()) {
            continue;
        }
        const Clock::time_point now = Clock::now();
        const bool goesOn = last_ == tracker.get() && now - lastTime_ < kOneMove;
        Step step = tracker->takeStep();
        if (goesOn) {
            steps_.back().redo = std::move(step.redo);
        } else {
            add(std::move(step));
        }
        last_ = tracker.get();
        lastTime_ = now;
    }
}

void UndoLog::startStep() {
    note();
    last_ = nullptr;
}

void UndoLog::settle() {
    for (const auto& tracker : trackers_) {
        tracker->restart();
    }
}

void UndoLog::restart(UndoScope scope) {
    const auto isOver = [&](UndoScope other) {
        return scope == UndoScope::Project || other == scope;
    };
    for (std::size_t index = steps_.size(); index-- > 0;) {
        if (isOver(steps_[index].scope)) {
            steps_.erase(steps_.begin() + static_cast<std::ptrdiff_t>(index));
            done_ -= index < done_ ? 1 : 0;
        }
    }
    for (const auto& tracker : trackers_) {
        if (isOver(tracker->scope())) {
            tracker->restart();
        }
    }
    last_ = nullptr;
}

std::string UndoLog::undo() {
    note();
    if (!canUndo()) {
        return {};
    }
    last_ = nullptr;
    const Step step = steps_[done_ - 1];
    step.undo();
    --done_;
    return step.title;
}

std::string UndoLog::redo() {
    note();
    if (!canRedo()) {
        return {};
    }
    last_ = nullptr;
    const Step step = steps_[done_];
    step.redo();
    ++done_;
    return step.title;
}

}  // namespace stageforge
