#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <deque>
#include <limits>
#include <memory>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "stagekit/plugin/game_moment.hpp"

namespace stageforge {

using Moment = std::shared_ptr<const stagekit::GameMoment>;

struct ShownThing {
    const stagekit::GameThing* about = nullptr;
    stagekit::Vec3 position;
    std::array<float, 4> turn{0, 0, 0, 1};
};

class MomentTrack {
public:
    using Clock = std::chrono::steady_clock;

    void receive(Moment moment, Clock::time_point now);
    void update(Clock::time_point now);
    void clear();

    [[nodiscard]] bool empty() const { return shown_ == nullptr; }
    [[nodiscard]] bool isMoving() const {
        return !moments_.empty() && playhead_ < moments_.back()->seconds;
    }
    [[nodiscard]] const stagekit::GameView& view() const { return view_; }
    [[nodiscard]] const std::vector<ShownThing>& things() const { return things_; }
    [[nodiscard]] std::size_t leftOut() const { return shown_ != nullptr ? shown_->leftOut : 0; }

private:
    void place();

    static constexpr double kBeforeAll = std::numeric_limits<double>::lowest();

    std::deque<Moment> moments_;
    double lag_ = 0;
    double pace_ = 0;
    double playhead_ = kBeforeAll;
    Moment shown_;
    Moment next_;
    std::unordered_map<std::string_view, const stagekit::GameThing*> nextThings_;
    stagekit::GameView view_;
    std::vector<ShownThing> things_;
};

}  // namespace stageforge
