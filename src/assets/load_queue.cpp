#include "assets/load_queue.hpp"

#include <utility>

namespace stageforge {

void LoadQueue::setStage(Task task) {
    const std::scoped_lock lock(mutex_);
    stage_ = std::move(task);
    changed_.notify_one();
}

void LoadQueue::setDraft(Task task) {
    const std::scoped_lock lock(mutex_);
    draft_ = std::move(task);
    changed_.notify_one();
}

void LoadQueue::addQuery(Task task) {
    const std::scoped_lock lock(mutex_);
    queries_.push_back(std::move(task));
    changed_.notify_one();
}

void LoadQueue::addModel(Task task) {
    const std::scoped_lock lock(mutex_);
    models_.push_back(std::move(task));
    changed_.notify_one();
}

void LoadQueue::cancel() {
    const std::scoped_lock lock(mutex_);
    stage_ = nullptr;
    draft_ = nullptr;
    queries_.clear();
    models_.clear();
    claimed_.clear();
    ++request_;
    std::erase_if(events_, [](const LoadEvent& event) {
        return !std::holds_alternative<StageList>(event) &&
               !std::holds_alternative<ActorList>(event);
    });
}

void LoadQueue::stop() {
    const std::scoped_lock lock(mutex_);
    stopping_ = true;
    ++request_;
    changed_.notify_one();
}

bool LoadQueue::pending() const {
    return draft_ || stage_ || !queries_.empty() || !models_.empty();
}

std::optional<LoadQueue::Job> LoadQueue::next(bool wait) {
    std::unique_lock lock(mutex_);
    if (wait) {
        changed_.wait(lock, [&] { return stopping_ || pending(); });
    }
    if (stopping_ || !pending()) {
        return std::nullopt;
    }
    Task task;
    if (draft_) {
        task = std::exchange(draft_, nullptr);
    } else if (stage_) {
        task = std::exchange(stage_, nullptr);
    } else if (!queries_.empty()) {
        task = std::move(queries_.front());
        queries_.pop_front();
    } else {
        task = std::move(models_.back());
        models_.pop_back();
    }
    working_ = true;
    return Job{std::move(task), request_};
}

void LoadQueue::finish() {
    const std::scoped_lock lock(mutex_);
    working_ = false;
}

bool LoadQueue::claim(const std::string& key, unsigned request) {
    const std::scoped_lock lock(mutex_);
    return request == request_ && claimed_.insert(key).second;
}

void LoadQueue::send(unsigned request, LoadEvent event) {
    {
        const std::scoped_lock lock(mutex_);
        if (request != request_) {
            return;
        }
        events_.push_back(std::move(event));
    }
    wake_();
}

void LoadQueue::announce(LoadEvent event) {
    {
        const std::scoped_lock lock(mutex_);
        events_.push_back(std::move(event));
    }
    wake_();
}

std::vector<LoadEvent> LoadQueue::takeEvents() {
    const std::scoped_lock lock(mutex_);
    return std::exchange(events_, {});
}

bool LoadQueue::hasTask() {
    const std::scoped_lock lock(mutex_);
    return pending();
}

bool LoadQueue::busy() {
    const std::scoped_lock lock(mutex_);
    return working_ || pending() || !events_.empty();
}

}  // namespace stageforge
