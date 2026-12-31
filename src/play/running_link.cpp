#include "play/running_link.hpp"

#include <algorithm>
#include <cstddef>
#include <exception>
#include <iostream>
#include <iterator>
#include <string_view>
#include <utility>

namespace stageforge {
namespace {

using namespace std::chrono_literals;

constexpr auto kSilence = 3s;
constexpr auto kRetryPause = 500ms;
constexpr auto kQuiet = 1s;
constexpr unsigned kLeastFailures = 2;
constexpr std::size_t kMostMoments = 2;
constexpr std::size_t kMostEdits = 32;
constexpr float kMostlyNext = 0.5F;

template <typename Part>
void renew(std::optional<Part>& old, const std::optional<Part>& newest) {
    if (newest) {
        old = newest;
    }
}

void keepNewest(std::vector<Moment>& moments) {
    if (moments.size() > kMostMoments) {
        moments.erase(moments.begin(), moments.end() - kMostMoments);
    }
}

stagekit::GameView skyNow(const stagekit::GameMoment& moment) {
    stagekit::GameView out = moment.view;
    if (moment.weatherBlend >= kMostlyNext && !moment.nextWeather.empty()) {
        out.weather = moment.nextWeather;
    }
    return out;
}

bool joins(const GameEdit& waiting, const GameEdit& next) {
    return waiting.kind != GameEdit::Kind::Remove && next.kind == GameEdit::Kind::Move;
}

stagekit::EditTicket send(stagekit::IRunningGame& game, const GameEdit& edit) {
    switch (edit.kind) {
        case GameEdit::Kind::Add: return game.add(edit.object);
        case GameEdit::Kind::Move: return game.move(edit.object);
        case GameEdit::Kind::Remove: return game.remove(edit.object.id);
    }
    return 0;
}

void letGo(stagekit::IRunningGame* game, bool holdsCamera, bool holdsStill) {
    const auto attempt = [&](std::string_view what, const auto& step) {
        try {
            step();
        } catch (const std::exception& error) {
            std::cerr << "the game " << what << ": " << error.what() << '\n';
        }
    };
    if (game != nullptr && holdsStill) {
        attempt("stands still", [&] { game->freeze(false); });
    }
    if (game != nullptr && holdsCamera) {
        attempt("kept the camera", [&] { game->releaseCamera(); });
    }
}

}  // namespace

RunningLink::~RunningLink() {
    {
        const std::scoped_lock lock(mutex_);
        stopping_ = true;
    }
    changed_.notify_one();
    if (thread_.joinable()) {
        thread_.join();
    }
}

void RunningLink::connect(const stagekit::IRunningGames& games, std::filesystem::path program) {
    aimAt({&games, std::move(program)});
    state_ = State::Connecting;
    if (!thread_.joinable()) {
        thread_ = std::thread([this] { work(); });
    }
}

void RunningLink::disconnect() {
    if (state_ != State::Off) {
        aimAt({});
    }
}

void RunningLink::aimAt(Target target) {
    {
        const std::scoped_lock lock(mutex_);
        ++session_;
        target_ = std::move(target);
        wish_.reset();
        releases_ = false;
        freezes_.reset();
        steps_ = 0;
        edits_.clear();
        hasArrived_ = false;
        news_ = {};
    }
    state_ = State::Off;
    heard_.reset();
    abilities_.clear();
    moments_.clear();
    results_.clear();
    changed_.notify_one();
}

void RunningLink::update() {
    News news;
    {
        const std::scoped_lock lock(mutex_);
        news = std::exchange(news_, {});
    }
    std::ranges::move(news.problems, std::back_inserter(problems_));
    if (news.abilities) {
        abilities_ = std::move(*news.abilities);
    }
    std::ranges::move(news.moments, std::back_inserter(moments_));
    keepNewest(moments_);
    std::ranges::move(news.results, std::back_inserter(results_));
    if (news.heard) {
        heard_ = std::move(news.heard);
        state_ = State::Connected;
        ++timesHeard_;
    }
    if (news.isLost) {
        disconnect();
    }
}

void RunningLink::setPause(std::chrono::milliseconds pause) {
    {
        const std::scoped_lock lock(mutex_);
        if (pause == std::exchange(pause_, pause)) {
            return;
        }
    }
    changed_.notify_one();
}

unsigned RunningLink::ask(const GameWish& wish) {
    if (!connected()) {
        return tickets_;
    }
    {
        const std::scoped_lock lock(mutex_);
        if (!wish_) {
            wish_.emplace();
        }
        renew(wish_->camera, wish.camera);
        renew(wish_->hour, wish.hour);
        renew(wish_->weather, wish.weather);
        renew(wish_->player, wish.player);
        releases_ = releases_ && !wish.camera;
        ++tickets_;
    }
    changed_.notify_one();
    return tickets_;
}

void RunningLink::releaseCamera() {
    if (!connected()) {
        return;
    }
    {
        const std::scoped_lock lock(mutex_);
        releases_ = true;
        if (wish_) {
            wish_->camera.reset();
        }
    }
    changed_.notify_one();
}

void RunningLink::freeze(bool on) {
    if (!connected()) {
        return;
    }
    {
        const std::scoped_lock lock(mutex_);
        freezes_ = on;
        steps_ = 0;
    }
    changed_.notify_one();
}

void RunningLink::advance() {
    if (!connected()) {
        return;
    }
    {
        const std::scoped_lock lock(mutex_);
        ++steps_;
    }
    changed_.notify_one();
}

unsigned RunningLink::change(GameEdit edit) {
    if (!connected()) {
        return 0;
    }
    {
        const std::scoped_lock lock(mutex_);
        ++tickets_;
        const auto last = std::ranges::find(
            edits_.rbegin(), edits_.rend(), edit.object.id,
            [](const QueuedEdit& each) -> const std::string& { return each.edit.object.id; });
        if (last != edits_.rend() && joins(last->edit, edit)) {
            last->ticket = tickets_;
            last->edit.object = std::move(edit.object);
        } else {
            edits_.push_back({tickets_, std::move(edit)});
        }
    }
    changed_.notify_one();
    return tickets_;
}

void RunningLink::work() {
    Talk talk;
    while (const std::optional<Order> order = nextOrder(talk)) {
        if (order->opens) {
            open(*order, talk);
        } else {
            carryOut(*order, talk);
        }
    }
    letGo(talk.game.get(), talk.holdsCamera, talk.hasFrozen);
}

bool RunningLink::hasOrders() const {
    return wish_ || releases_ || freezes_ || steps_ > 0 || !edits_.empty();
}

bool RunningLink::isAsked(const Talk& talk) const {
    return stopping_ || session_ != talk.session || (talk.game != nullptr && hasOrders());
}

RunningLink::Clock::time_point RunningLink::nextLook(const Talk& talk) const {
    if (talk.game == nullptr) {
        return Clock::time_point::max();
    }
    const auto allowed = talk.looked + (talk.failures > 0 ? std::max(pause_, kRetryPause) : pause_);
    return talk.isFed && !hasArrived_ ? std::max(allowed, talk.heard + kQuiet) : allowed;
}

std::vector<RunningLink::QueuedEdit> RunningLink::nextEdits() {
    const auto count = static_cast<std::ptrdiff_t>(std::min(edits_.size(), kMostEdits));
    const auto end = edits_.begin() + count;
    std::vector<QueuedEdit> out(std::move_iterator(edits_.begin()), std::move_iterator(end));
    edits_.erase(edits_.begin(), end);
    return out;
}

std::optional<RunningLink::Order> RunningLink::nextOrder(const Talk& talk) {
    std::unique_lock lock(mutex_);
    while (!isAsked(talk) && Clock::now() < nextLook(talk)) {
        if (talk.game == nullptr) {
            changed_.wait(lock);
        } else {
            changed_.wait_until(lock, nextLook(talk));
        }
    }
    if (stopping_) {
        return std::nullopt;
    }
    if (session_ != talk.session) {
        return Order{.session = session_, .opens = target_};
    }
    Order out{.session = session_,
              .wish = std::exchange(wish_, std::nullopt),
              .ticket = tickets_,
              .releases = std::exchange(releases_, false),
              .freezes = std::exchange(freezes_, std::nullopt),
              .steps = std::exchange(steps_, 0),
              .edits = nextEdits(),
              .looks = Clock::now() >= nextLook(talk)};
    hasArrived_ = hasArrived_ && !out.looks;
    return out;
}

void RunningLink::carryOut(const Order& order, Talk& talk) {
    if (order.looks) {
        look(talk);
    }
    if (talk.game == nullptr) {
        return;
    }
    stopOrGoOn(order, talk);
    for (const QueuedEdit& queued : order.edits) {
        makeEdit(queued, talk);
    }
    talk.wantsCamera = talk.wantsCamera && !order.releases;
    if (order.wish) {
        grant(*order.wish, talk);
        if (talk.isFed) {
            take(talk);
        }
        talk.tried = order.ticket;
    }
    if (talk.holdsCamera && !talk.wantsCamera) {
        attempt(talk, [&] {
            talk.game->releaseCamera();
            talk.holdsCamera = false;
        });
    }
}

void RunningLink::stopOrGoOn(const Order& order, Talk& talk) {
    if (order.freezes) {
        attempt(talk, [&] {
            talk.game->freeze(*order.freezes);
            talk.hasFrozen = *order.freezes;
            talk.sawFrozen = false;
        });
    }
    for (unsigned step = 0; step < order.steps; ++step) {
        if (!attempt(talk, [&] { talk.game->advance(); })) {
            return;
        }
    }
}

void RunningLink::makeEdit(const QueuedEdit& queued, Talk& talk) {
    try {
        talk.edits.insert_or_assign(send(*talk.game, queued.edit), queued.ticket);
    } catch (const std::exception& error) {
        tell(talk, [&](News& news) { news.results.push_back({queued.ticket, error.what()}); });
    }
}

void RunningLink::hearEdits(const stagekit::GameMoment& moment, Talk& talk) {
    std::vector<EditResult> results;
    for (const stagekit::EditAnswer& answer : moment.answers) {
        if (const auto edit = talk.edits.extract(answer.ticket)) {
            results.push_back({edit.mapped(), answer.refusal});
        }
    }
    if (!results.empty()) {
        tell(talk,
             [&](News& news) { std::ranges::move(results, std::back_inserter(news.results)); });
    }
}

void RunningLink::grant(const GameWish& wish, Talk& talk) {
    bool isGranted = true;
    const auto step = [&](const auto& part, const auto& call) {
        if (part) {
            talk.holdsCamera = true;
            isGranted = attempt(talk, [&] { call(*part); }) && isGranted;
        }
    };
    talk.wantsCamera = talk.wantsCamera || wish.camera.has_value();
    step(wish.hour, [&](float hour) { talk.game->setHour(hour); });
    step(wish.weather, [&](const std::string& name) { talk.game->setWeather(name); });
    step(wish.player,
         [&](const PlayerSpot& spot) { talk.game->placePlayer(spot.position, spot.heading); });
    step(wish.camera, [&](const stagekit::CameraPose& camera) { talk.game->aim(camera); });
    if (isGranted) {
        talk.told.clear();
    }
}

void RunningLink::open(const Order& order, Talk& talk) {
    letGo(talk.game.get(), talk.holdsCamera, talk.hasFrozen);
    talk = Talk{.session = order.session};
    if (order.opens->games == nullptr) {
        return;
    }
    attempt(talk, [&] { talk.game = order.opens->games->connect(order.opens->program); });
    if (talk.game == nullptr) {
        tell(talk, [](News& news) { news.isLost = true; });
        return;
    }
    attempt(talk, [&] {
        const stagekit::GameAbilities abilities = talk.game->abilities();
        tell(talk, [&](News& news) { news.abilities = abilities; });
        talk.game->onArrival([this] {
            {
                const std::scoped_lock lock(mutex_);
                hasArrived_ = true;
            }
            changed_.notify_one();
        });
    });
    talk.heard = Clock::now();
    look(talk);
}

void RunningLink::look(Talk& talk) {
    const bool isQuiet = !talk.isFed || Clock::now() - talk.heard >= kQuiet;
    if (take(talk) || !isQuiet) {
        talk.looked = Clock::now();
        return;
    }
    std::optional<Heard> heard;
    attempt(talk, [&] {
        heard = Heard{.view = talk.game->view(), .after = talk.tried, .isFrozen = talk.isFrozen};
    });
    talk.looked = Clock::now();
    if (!heard) {
        noteSilence(talk);
        return;
    }
    talk.heard = talk.looked;
    talk.failures = 0;
    tell(talk, [&](News& news) { news.heard = std::move(heard); });
}

bool RunningLink::take(Talk& talk) {
    Moment moment;
    attempt(talk, [&] {
        if (std::optional<stagekit::GameMoment> newest = talk.game->moment()) {
            moment = std::make_shared<const stagekit::GameMoment>(std::move(*newest));
        }
    });
    if (moment == nullptr) {
        return false;
    }
    talk.isFed = true;
    talk.isFrozen = moment->isFrozen;
    talk.hasFrozen = talk.hasFrozen && (moment->isFrozen || !talk.sawFrozen);
    talk.sawFrozen = moment->isFrozen;
    hearEdits(*moment, talk);
    talk.heard = Clock::now();
    talk.failures = 0;
    tell(talk, [&](News& news) {
        news.heard = Heard{.view = skyNow(*moment), .after = talk.tried, .isFrozen = talk.isFrozen};
        news.moments.push_back(moment);
        keepNewest(news.moments);
    });
    return true;
}

void RunningLink::noteSilence(Talk& talk) {
    ++talk.failures;
    if (talk.failures >= kLeastFailures && talk.looked - talk.heard > kSilence) {
        talk.game.reset();
        talk.holdsCamera = false;
        talk.hasFrozen = false;
        tell(talk, [](News& news) { news.isLost = true; });
    }
}

bool RunningLink::attempt(Talk& talk, const std::function<void()>& step) {
    try {
        step();
        return true;
    } catch (const std::exception& error) {
        complain(talk, error.what());
        return false;
    }
}

void RunningLink::complain(Talk& talk, const std::string& problem) {
    if (std::exchange(talk.told, problem) != problem) {
        tell(talk, [&](News& news) { news.problems.push_back(problem); });
    }
}

void RunningLink::tell(const Talk& talk, const std::function<void(News&)>& change) {
    bool wasTold = false;
    {
        const std::scoped_lock lock(mutex_);
        if (session_ != talk.session) {
            return;
        }
        change(news_);
        wasTold = std::exchange(news_.isTold, true);
    }
    if (wake_ && !wasTold) {
        wake_();
    }
}

}  // namespace stageforge
