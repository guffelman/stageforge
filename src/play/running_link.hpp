#pragma once

#include <chrono>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#include "play/moment_track.hpp"
#include "stagekit/plugin/running_game.hpp"

namespace stageforge {

struct PlayerSpot {
    stagekit::Vec3 position;
    float heading = 0;
};

struct GameEdit {
    enum class Kind { Add, Move, Remove };

    Kind kind = Kind::Move;
    stagekit::PlacedObject object;
};

struct EditResult {
    unsigned ticket = 0;
    std::string refusal;
};

struct GameWish {
    std::optional<stagekit::CameraPose> camera;
    std::optional<float> hour;
    std::optional<std::string> weather;
    std::optional<PlayerSpot> player;
};

class RunningLink {
public:
    enum class State { Off, Connecting, Connected };

    struct Heard {
        stagekit::GameView view;
        unsigned after = 0;
        bool isFrozen = false;
        float pace = 1;
    };

    explicit RunningLink(std::function<void()> wake = {}) : wake_(std::move(wake)) {}
    ~RunningLink();
    RunningLink(const RunningLink&) = delete;
    RunningLink& operator=(const RunningLink&) = delete;

    void connect(const stagekit::IRunningGames& games, std::filesystem::path program);
    void disconnect();
    void update();
    void setPause(std::chrono::milliseconds pause);
    unsigned ask(const GameWish& wish);
    void releaseCamera();
    void freeze(bool on);
    void advance();
    unsigned change(GameEdit edit);

    [[nodiscard]] State state() const { return state_; }
    [[nodiscard]] bool connected() const { return state_ == State::Connected; }
    [[nodiscard]] const std::optional<Heard>& heard() const { return heard_; }
    [[nodiscard]] unsigned timesHeard() const { return timesHeard_; }
    [[nodiscard]] const stagekit::GameAbilities& abilities() const { return abilities_; }
    [[nodiscard]] bool can(stagekit::GameAbility what) const { return abilities_.contains(what); }
    [[nodiscard]] std::vector<Moment> takeMoments() { return std::exchange(moments_, {}); }
    [[nodiscard]] std::vector<EditResult> takeResults() { return std::exchange(results_, {}); }
    [[nodiscard]] std::vector<std::string> takeProblems() { return std::exchange(problems_, {}); }

private:
    using Clock = std::chrono::steady_clock;

    struct Target {
        const stagekit::IRunningGames* games = nullptr;
        std::filesystem::path program;
    };

    struct QueuedEdit {
        unsigned ticket = 0;
        GameEdit edit;
    };

    struct Order {
        unsigned session = 0;
        std::optional<Target> opens;
        std::optional<GameWish> wish;
        unsigned ticket = 0;
        bool releases = false;
        std::optional<bool> freezes;
        unsigned steps = 0;
        std::vector<QueuedEdit> edits;
        bool looks = false;
    };

    struct Talk {
        unsigned session = 0;
        std::unique_ptr<stagekit::IRunningGame> game;
        unsigned tried = 0;
        unsigned failures = 0;
        bool holdsCamera = false;
        bool wantsCamera = false;
        bool isFed = false;
        bool isFrozen = false;
        bool hasFrozen = false;
        bool sawFrozen = false;
        std::unordered_map<stagekit::EditTicket, unsigned> edits;
        std::string told;
        Clock::time_point looked;
        Clock::time_point heard;
    };

    struct News {
        std::optional<Heard> heard;
        std::optional<stagekit::GameAbilities> abilities;
        std::vector<Moment> moments;
        std::vector<EditResult> results;
        std::vector<std::string> problems;
        bool isLost = false;
        bool isTold = false;
    };

    void aimAt(Target target);
    [[nodiscard]] bool hasOrders() const;
    [[nodiscard]] bool isAsked(const Talk& talk) const;
    [[nodiscard]] std::vector<QueuedEdit> nextEdits();
    [[nodiscard]] Clock::time_point nextLook(const Talk& talk) const;
    void work();
    [[nodiscard]] std::optional<Order> nextOrder(const Talk& talk);
    void carryOut(const Order& order, Talk& talk);
    void grant(const GameWish& wish, Talk& talk);
    bool attempt(Talk& talk, const std::function<void()>& step);
    void stopOrGoOn(const Order& order, Talk& talk);
    void makeEdit(const QueuedEdit& queued, Talk& talk);
    void hearEdits(const stagekit::GameMoment& moment, Talk& talk);
    void open(const Order& order, Talk& talk);
    void look(Talk& talk);
    bool take(Talk& talk);
    void noteSilence(Talk& talk);
    void complain(Talk& talk, const std::string& problem);
    void tell(const Talk& talk, const std::function<void(News&)>& change);

    std::function<void()> wake_;
    State state_ = State::Off;
    std::optional<Heard> heard_;
    unsigned timesHeard_ = 0;
    stagekit::GameAbilities abilities_;
    std::vector<Moment> moments_;
    std::vector<EditResult> results_;
    unsigned tickets_ = 0;
    std::vector<std::string> problems_;

    std::mutex mutex_;
    std::condition_variable changed_;
    unsigned session_ = 0;
    Target target_;
    std::optional<GameWish> wish_;
    bool releases_ = false;
    std::optional<bool> freezes_;
    unsigned steps_ = 0;
    std::deque<QueuedEdit> edits_;
    bool hasArrived_ = false;
    bool stopping_ = false;
    std::chrono::milliseconds pause_{0};
    News news_;
    std::thread thread_;
};

}  // namespace stageforge
