#pragma once

#include <array>
#include <cstddef>
#include <string>

#include "stagekit/plugin/worlds.hpp"

namespace stageforge {

class PlaceAxes {
public:
    using Three = std::array<stagekit::PlaceAxis, 3>;

    PlaceAxes() = default;
    explicit PlaceAxes(Three axes);

    [[nodiscard]] const std::string& name(std::size_t axis) const { return axes_.at(axis).name; }
    [[nodiscard]] char line(std::size_t axis) const;
    [[nodiscard]] stagekit::Vec3 written(const stagekit::Vec3& position) const;
    [[nodiscard]] stagekit::Vec3 read(const stagekit::Vec3& numbers) const;
    [[nodiscard]] std::string text(const stagekit::Vec3& position) const;
    [[nodiscard]] std::string groundText(const stagekit::Vec3& position) const;

private:
    Three axes_{{{"X", {1, 0, 0}}, {"Y", {0, 1, 0}}, {"Z", {0, 0, 1}}}};
};

}  // namespace stageforge
