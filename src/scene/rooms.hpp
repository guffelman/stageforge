#pragma once

#include <map>
#include <set>

#include "scene/room_places.hpp"

namespace stageforge {

class Rooms {
public:
    Rooms() = default;
    explicit Rooms(const Scene& scene);

    void show(std::optional<unsigned> room);
    void place(const Scene& scene, const RoomGround& ground);
    stagekit::Matrix enter(std::optional<unsigned> room);
    [[nodiscard]] std::optional<unsigned> current() const { return current_; }
    [[nodiscard]] bool shows(std::optional<unsigned> room) const;
    [[nodiscard]] std::set<unsigned> shown() const;
    [[nodiscard]] std::set<unsigned> near() const;
    [[nodiscard]] stagekit::Matrix shift(std::optional<unsigned> room) const;

private:
    [[nodiscard]] std::vector<std::set<unsigned>> groups() const;
    [[nodiscard]] stagekit::Matrix placeOf(std::optional<unsigned> room) const;

    std::set<unsigned> all_;
    std::map<unsigned, std::set<unsigned>> neighbors_;
    std::optional<unsigned> current_;
    RoomPlaces places_;
    stagekit::Matrix entered_;
};

}  // namespace stageforge
