#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "editor/navigator.hpp"
#include "project/project_views.hpp"
#include "world/world_stream.hpp"

namespace stageforge {

class Travel {
public:
    struct Stop {
        std::string title;
        StageView view;
        bool seeksGround = false;
    };

    Travel(WorldStream& world, Navigator& navigator) : world_(world), navigator_(navigator) {}

    void reset();
    void go(Stop stop);
    void goToSpot(const stagekit::WorldSpot& spot);
    void goToPoint(const stagekit::Vec3& position);
    void goToThing(const std::string& title, const stagekit::Vec3& middle, float size);
    void goToArea(const std::string& title, const stagekit::Vec3& middle, float size);
    void goAbove(float x, float z);
    void back();
    void forward();
    void cancel();
    [[nodiscard]] bool update();

    [[nodiscard]] Stop stopAt(const stagekit::WorldSpot& spot) const;
    [[nodiscard]] const std::optional<Stop>& target() const { return target_; }
    [[nodiscard]] stagekit::Vec3 inView() const;
    [[nodiscard]] bool canGoBack() const { return !past_.empty(); }
    [[nodiscard]] bool canGoForward() const { return !future_.empty(); }

private:
    enum class Way { New, Back, Forward };

    void head(Stop stop, Way way);
    void arrive();
    void seekGround();
    [[nodiscard]] float heightNear(float x, float z) const;
    [[nodiscard]] Stop here() const;
    [[nodiscard]] Stop looking(std::string title, const stagekit::Vec3& at, float yaw) const;

    WorldStream& world_;
    Navigator& navigator_;
    std::vector<Stop> past_;
    std::vector<Stop> future_;
    std::optional<Stop> target_;
    std::optional<stagekit::Vec3> groundless_;
    Way way_ = Way::New;
    std::string title_;
};

}  // namespace stageforge
