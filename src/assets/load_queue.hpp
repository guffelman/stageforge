#pragma once

#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "assets/load_events.hpp"

namespace stageforge {

class LoadQueue {
public:
    using Task = std::function<void(unsigned request)>;

    struct Job {
        Task task;
        unsigned request = 0;
    };

    explicit LoadQueue(std::function<void()> wake) : wake_(std::move(wake)) {}

    void setStage(Task task);
    void setDraft(Task task);
    void addQuery(Task task);
    void addProjectWork(Task task);
    void addModel(Task task);
    void cancel();
    void stop();

    [[nodiscard]] std::optional<Job> next(bool wait);
    void finish();
    [[nodiscard]] bool claim(const std::string& key, unsigned request);
    void send(unsigned request, LoadEvent event);
    void announce(LoadEvent event);

    [[nodiscard]] std::vector<LoadEvent> takeEvents();
    [[nodiscard]] bool busy();
    [[nodiscard]] bool hasTask();
    [[nodiscard]] bool stopping() const { return stopping_; }
    [[nodiscard]] unsigned request() const { return request_; }

private:
    struct Waiting {
        LoadEvent event;
        bool outlivesStage = false;
    };

    [[nodiscard]] bool pending() const;

    std::function<void()> wake_;
    std::mutex mutex_;
    std::condition_variable changed_;
    Task stage_;
    Task draft_;
    std::deque<Task> queries_;
    std::deque<Task> projectWork_;
    std::vector<Task> models_;
    std::set<std::string> claimed_;
    std::vector<Waiting> waiting_;
    std::atomic<unsigned> request_ = 0;
    std::atomic<bool> stopping_ = false;
    bool working_ = false;
};

}  // namespace stageforge
