#include "scene/room_places.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iterator>
#include <optional>

#include "courage/level/angles.hpp"
#include "courage/level/exits.hpp"
#include "scene/level.hpp"

namespace stageforge {
namespace {

using stagekit::Matrix;
using stagekit::Vec3;
using Cell = std::array<int, 3>;
using Cells = std::set<Cell>;

constexpr float kCellSize = 400;
constexpr int kMostSteps = 64;
constexpr double kSharedBySeam = 0.1;
constexpr double kSharedByFloors = 0.25;
constexpr std::ptrdiff_t kStrayShare = 100;
constexpr float kGapStep = 200;
constexpr int kGaps = 30;
constexpr float kDoorReach = 1000;
constexpr float kDoorTurn = 45;
constexpr std::size_t kDoorsTried = 4;
constexpr float kRoomBetween = 2000;

struct Group {
    std::set<unsigned> rooms;
    std::vector<Vec3> points;
};

struct Doorway {
    const Object* there = nullptr;
    const Object* back = nullptr;

    [[nodiscard]] float gap() const { return stagekit::length(there->position - back->position); }
    [[nodiscard]] float turn() const {
        return std::remainder(yawDegrees(*back) + 180 - yawDegrees(*there), 360.0F);
    }
};

Cell cellOf(const Vec3& point) {
    const auto at = [](float value) { return static_cast<int>(std::floor(value / kCellSize)); };
    return {at(point.x), at(point.y), at(point.z)};
}

void addPoints(const stagekit::Triangle& triangle, std::vector<Vec3>& out) {
    const auto& [a, b, c] = triangle.corners;
    const float longest = std::max({stagekit::length(b - a), stagekit::length(c - a)});
    const int steps = std::clamp(static_cast<int>(longest / kCellSize) + 1, 1, kMostSteps);
    for (int u = 0; u <= steps; ++u) {
        for (int v = 0; v <= steps - u; ++v) {
            const float step = 1 / static_cast<float>(steps);
            out.push_back(a + (b - a) * (static_cast<float>(u) * step) +
                          (c - a) * (static_cast<float>(v) * step));
        }
    }
}

Cells cellsOf(const Group& group, const Matrix& place) {
    Cells out;
    for (const Vec3& point : group.points) {
        out.insert(cellOf(place.point(point)));
    }
    return out;
}

double shared(const Cells& cells, const Cells& taken) {
    if (cells.empty() || taken.empty()) {
        return 0;
    }
    const auto count =
        std::ranges::count_if(cells, [&](const Cell& cell) { return taken.contains(cell); });
    return static_cast<double>(count) / static_cast<double>(std::min(cells.size(), taken.size()));
}

struct Span {
    float low = 0;
    float high = 0;
};

Span widthOf(const Cells& cells) {
    const auto stray = std::ssize(cells) / kStrayShare;
    const Cell& low = *std::next(cells.begin(), stray);
    const Cell& high = *std::prev(cells.end(), stray + 1);
    return {static_cast<float>(low[0]) * kCellSize, static_cast<float>(high[0] + 1) * kCellSize};
}

class Layout {
public:
    explicit Layout(const Scene& scene) : scene_(scene) {}

    [[nodiscard]] RoomPlaces place(std::vector<Group> groups);

private:
    void settle(const Group& group, const Matrix& place);
    [[nodiscard]] std::optional<Matrix> unmoved(const Group& group, double mostShared) const;
    [[nodiscard]] std::optional<Matrix> joined(const Group& group) const;
    [[nodiscard]] Matrix beside(const Group& group) const;
    [[nodiscard]] std::vector<Doorway> doorways(const Group& group) const;
    [[nodiscard]] std::optional<Matrix> met(const Group& group) const;
    [[nodiscard]] std::vector<const Object*> arrivals(unsigned from, unsigned to) const;
    [[nodiscard]] unsigned roomOf(const Object& object) const {
        return scene_.files()[object.file].room.value_or(arrivalRoom(object));
    }

    const Scene& scene_;
    RoomPlaces places_;
    Cells taken_;
    Cells unmoved_;
};

std::vector<const Object*> Layout::arrivals(unsigned from, unsigned to) const {
    std::vector<const Object*> out;
    for (const auto& [id, exit] : scene_.objects()) {
        const bool leads = exit.isExitRow() && exit.exit && exit.exit->stage == scene_.stage() &&
                           exit.exit->room == to && scene_.files()[exit.file].room == from;
        if (!leads) {
            continue;
        }
        const auto spawn = std::ranges::find_if(scene_.objects(), [&](const auto& entry) {
            const Object& object = entry.second;
            return object.isSpawn() && roomOf(object) == to &&
                   arrivalNumber(object) == exit.exit->spawn;
        });
        if (spawn != scene_.objects().end()) {
            out.push_back(&spawn->second);
        }
    }
    return out;
}

std::vector<Doorway> Layout::doorways(const Group& group) const {
    std::vector<Doorway> out;
    for (const auto& [placed, place] : places_) {
        for (const unsigned room : group.rooms) {
            const std::vector<const Object*> back = arrivals(room, placed);
            for (const Object* there : arrivals(placed, room)) {
                for (const Object* one : back) {
                    out.push_back({there, one});
                }
            }
        }
    }
    return out;
}

std::optional<Matrix> Layout::met(const Group& group) const {
    for (const Doorway& doorway : doorways(group)) {
        if (doorway.gap() < kDoorReach && std::abs(doorway.turn()) < kDoorTurn) {
            return places_.at(roomOf(*doorway.back));
        }
    }
    return std::nullopt;
}

std::optional<Matrix> Layout::joined(const Group& group) const {
    std::optional<Matrix> best;
    double least = 1;
    std::vector<Doorway> nearest = doorways(group);
    std::ranges::sort(nearest, {}, &Doorway::gap);
    nearest.resize(std::min(nearest.size(), kDoorsTried));
    for (const Doorway& doorway : nearest) {
        const auto& [there, back] = doorway;
        const Matrix turn = stagekit::Placement{{}, {0, doorway.turn(), 0}}.matrix();
        const Vec3 out = stagekit::facingOf(back->angle[1]) * -1.0F;
        for (int gap = 0; gap < kGaps; ++gap) {
            const Vec3 spot = back->position + out * (static_cast<float>(gap) * kGapStep);
            const Matrix local(turn.column(0), turn.column(1), turn.column(2),
                               spot - turn.point(there->position));
            const Matrix place = places_.at(roomOf(*back)) * local;
            if (const double now = shared(cellsOf(group, place), taken_); now < least) {
                least = now;
                best = place;
            }
        }
    }
    return best;
}

Matrix Layout::beside(const Group& group) const {
    const Cells own = cellsOf(group, {});
    if (taken_.empty() || own.empty()) {
        return {};
    }
    const float shift = widthOf(taken_).high + kRoomBetween - widthOf(own).low;
    return stagekit::Placement{{shift, 0, 0}, {}}.matrix();
}

std::optional<Matrix> Layout::unmoved(const Group& group, double mostShared) const {
    return shared(cellsOf(group, {}), unmoved_) < mostShared ? std::optional(Matrix())
                                                             : std::nullopt;
}

void Layout::settle(const Group& group, const Matrix& place) {
    for (const unsigned room : group.rooms) {
        places_[room] = place;
    }
    const Cells cells = cellsOf(group, place);
    taken_.insert(cells.begin(), cells.end());
    if (place.cells() == Matrix().cells()) {
        unmoved_.insert(cells.begin(), cells.end());
    }
}

RoomPlaces Layout::place(std::vector<Group> groups) {
    while (!groups.empty()) {
        const auto settleFirst = [&](const auto& find) {
            for (auto group = groups.begin(); group != groups.end(); ++group) {
                if (const std::optional<Matrix> place = find(*group)) {
                    settle(*group, *place);
                    groups.erase(group);
                    return true;
                }
            }
            return false;
        };
        const auto unmoved = [&](double mostShared) {
            return
                [this, mostShared](const Group& group) { return this->unmoved(group, mostShared); };
        };
        const bool settled = settleFirst([&](const Group& group) { return met(group); }) ||
                             settleFirst(unmoved(kSharedBySeam)) ||
                             settleFirst([&](const Group& group) { return joined(group); }) ||
                             settleFirst(unmoved(kSharedByFloors));
        if (!settled) {
            settle(groups.front(), beside(groups.front()));
            groups.erase(groups.begin());
        }
    }
    return std::move(places_);
}

}  // namespace

RoomPlaces placeRooms(const Scene& scene, const std::vector<std::set<unsigned>>& groups,
                      const RoomGround& ground) {
    std::vector<Group> all;
    for (const std::set<unsigned>& rooms : groups) {
        Group& group = all.emplace_back(Group{rooms, {}});
        for (const unsigned room : rooms) {
            const auto found = ground.find(room);
            if (found == ground.end()) {
                continue;
            }
            for (const stagekit::Triangle& triangle : found->second->triangles) {
                addPoints(triangle, group.points);
            }
        }
    }
    return Layout(scene).place(std::move(all));
}

}  // namespace stageforge
