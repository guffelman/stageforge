#pragma once

#include <chrono>
#include <functional>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace stageforge {

enum class UndoScope { Project, Stage };

template <typename Value>
struct TrackedValue {
    std::string title;
    UndoScope scope = UndoScope::Project;
    std::function<unsigned()> revision;
    std::function<const Value&()> read;
    std::function<void(const Value&)> write;
};

class UndoLog {
public:
    using Action = std::function<void()>;

    struct Step {
        std::string title;
        UndoScope scope = UndoScope::Project;
        Action undo;
        Action redo;
    };

    template <typename Value>
    void track(TrackedValue<Value> value) {
        trackers_.push_back(std::make_unique<Tracker<Value>>(std::move(value)));
    }
    void add(Step step);
    void note();
    void settle();
    void startStep();
    void restart(UndoScope scope);

    std::string undo();
    std::string redo();
    [[nodiscard]] bool canUndo() const { return done_ > 0; }
    [[nodiscard]] bool canRedo() const { return done_ < steps_.size(); }

private:
    using Clock = std::chrono::steady_clock;

    class ITracker {
    public:
        ITracker() = default;
        ITracker(const ITracker&) = delete;
        ITracker& operator=(const ITracker&) = delete;
        virtual ~ITracker() = default;

        [[nodiscard]] virtual UndoScope scope() const = 0;
        [[nodiscard]] virtual bool changed() = 0;
        [[nodiscard]] virtual Step takeStep() = 0;
        virtual void restart() = 0;
    };

    template <typename Value>
    class Tracker final : public ITracker {
    public:
        explicit Tracker(TrackedValue<Value> value) : value_(std::move(value)) { restart(); }

        [[nodiscard]] UndoScope scope() const override { return value_.scope; }
        [[nodiscard]] bool changed() override {
            const unsigned now = value_.revision();
            return std::exchange(revision_, now) != now && value_.read() != seen_;
        }
        [[nodiscard]] Step takeStep() override {
            Value before = std::exchange(seen_, value_.read());
            return {value_.title, value_.scope, [this, before = std::move(before)] { set(before); },
                    [this, after = seen_] { set(after); }};
        }
        void restart() override {
            revision_ = value_.revision();
            seen_ = value_.read();
        }

    private:
        void set(const Value& value) {
            value_.write(value);
            restart();
        }

        TrackedValue<Value> value_;
        Value seen_;
        unsigned revision_ = 0;
    };

    std::vector<std::unique_ptr<ITracker>> trackers_;
    std::vector<Step> steps_;
    std::size_t done_ = 0;
    const ITracker* last_ = nullptr;
    Clock::time_point lastTime_;
};

}  // namespace stageforge
