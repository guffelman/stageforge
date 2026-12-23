#pragma once

#include <map>
#include <set>

#include "scene/scene.hpp"

namespace stageforge {

class Rooms {
public:
    Rooms() = default;
    explicit Rooms(const Scene& scene);

    void show(std::optional<unsigned> room) { current_ = room; }
    [[nodiscard]] std::optional<unsigned> current() const { return current_; }
    [[nodiscard]] bool shows(std::optional<unsigned> room) const;
    [[nodiscard]] std::set<unsigned> shown() const;

private:
    std::set<unsigned> all_;
    std::map<unsigned, std::set<unsigned>> neighbors_;
    std::optional<unsigned> current_;
};

}  // namespace stageforge
