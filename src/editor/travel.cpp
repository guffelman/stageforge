#include "editor/travel.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

#include "world/world_info.hpp"
#include "world/world_picker.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;

constexpr float kBehind = 12;
constexpr float kAbove = 6;
constexpr float kAway = 1.3F;
constexpr float kFarthestAway = 400;
constexpr float kThingPitch = -0.35F;
constexpr float kLookDown = -0.2F;
constexpr float kOverGround = 40;
constexpr float kOverPitch = -0.4F;
constexpr float kAreaPitch = -0.6F;
constexpr float kAreaAway = 0.8F;
constexpr float kNearestArea = 60;
constexpr float kFarthestArea = 900;
constexpr float kMostAhead = 2;
constexpr float kSkyHigh = 3000;
constexpr std::size_t kMostStops = 100;

float radians(float degrees) { return degrees * std::numbers::pi_v<float> / 180; }

void keep(std::vector<Travel::Stop>& stops, Travel::Stop stop) {
    stops.push_back(std::move(stop));
    if (stops.size() > kMostStops) {
        stops.erase(stops.begin());
    }
}

}  // namespace

void Travel::reset() {
    past_.clear();
    future_.clear();
    target_.reset();
    groundless_.reset();
    title_.clear();
}

Travel::Stop Travel::here() const { return {title_, navigator_.stageView()}; }

Travel::Stop Travel::looking(std::string title, const Vec3& at, float yaw) const {
    StageView view = navigator_.stageView();
    const Vec3 forward{-std::sin(yaw), 0, -std::cos(yaw)};
    view.eye = world_.place().inScene(at - forward * kBehind + Vec3{0, kAbove, 0});
    view.yaw = yaw;
    view.pitch = kLookDown;
    return {std::move(title), view};
}

Travel::Stop Travel::stopAt(const stagekit::WorldSpot& spot) const {
    return looking(spot.title, spot.position, radians(spot.heading) + std::numbers::pi_v<float>);
}

void Travel::goToSpot(const stagekit::WorldSpot& spot) { go(stopAt(spot)); }

void Travel::goToPoint(const Vec3& position) {
    go(looking(world_.place().axes.text(position), position, navigator_.camera().yaw()));
}

void Travel::goToThing(const std::string& title, const Vec3& middle, float size) {
    StageView view = navigator_.stageView();
    const float away = std::clamp(size * kAway, kAbove, kFarthestAway);
    const Vec3 forward{-std::sin(view.yaw) * std::cos(kThingPitch), std::sin(kThingPitch),
                       -std::cos(view.yaw) * std::cos(kThingPitch)};
    view.eye = world_.place().inScene(middle - forward * away);
    view.pitch = kThingPitch;
    go({title, view});
}

float Travel::heightNear(float x, float z) const {
    const auto& spots = world_.info().spots;
    const auto nearest = std::ranges::min_element(spots, {}, [&](const auto& spot) {
        return std::hypot(spot.position.x - x, spot.position.z - z);
    });
    return nearest != spots.end() ? nearest->position.y : world_.place().origin.y;
}

void Travel::goToArea(const std::string& title, const Vec3& middle, float size) {
    StageView view = navigator_.stageView();
    const float away = std::clamp(size * kAreaAway, kNearestArea, kFarthestArea);
    const Vec3 forward{-std::sin(view.yaw) * std::cos(kAreaPitch), std::sin(kAreaPitch),
                       -std::cos(view.yaw) * std::cos(kAreaPitch)};
    const Vec3 ground{middle.x, std::fmax(middle.y, heightNear(middle.x, middle.z)), middle.z};
    view.eye = world_.place().inScene(ground - forward * away);
    view.pitch = kAreaPitch;
    go({title, view});
}

Vec3 Travel::inView() const {
    const Camera& camera = navigator_.camera();
    const Vec3 eye = world_.place().inGame(camera.eye());
    const float over = std::fmax(eye.y - heightNear(eye.x, eye.z), 0.0F);
    const float ahead =
        camera.pitch() < 0 ? std::fmin(1 / std::tan(-camera.pitch()), kMostAhead) : kMostAhead;
    const Vec3 forward{-std::sin(camera.yaw()), 0, -std::cos(camera.yaw())};
    return eye + forward * (over * ahead);
}

void Travel::goAbove(float x, float z) {
    const float height = heightNear(x, z);
    StageView view = navigator_.stageView();
    view.eye = world_.place().inScene({x, height + kOverGround, z});
    view.pitch = kOverPitch;
    go({world_.place().axes.groundText({x, height, z}), view, true});
}

void Travel::go(Stop stop) { head(std::move(stop), Way::New); }

void Travel::back() {
    if (canGoBack()) {
        head(past_.back(), Way::Back);
    }
}

void Travel::forward() {
    if (canGoForward()) {
        head(future_.back(), Way::Forward);
    }
}

void Travel::head(Stop stop, Way way) {
    target_ = std::move(stop);
    way_ = way;
    world_.prepare(target_->view.eye);
}

void Travel::cancel() {
    target_.reset();
    world_.prepare(std::nullopt);
}

void Travel::arrive() {
    Stop stop = *std::exchange(target_, std::nullopt);
    if (way_ == Way::New) {
        future_.clear();
        keep(past_, here());
    } else if (way_ == Way::Back) {
        past_.pop_back();
        keep(future_, here());
    } else {
        future_.pop_back();
        keep(past_, here());
    }
    title_ = std::move(stop.title);
    stop.view.hour = navigator_.hour();
    navigator_.goTo(stop.view);
    groundless_ = stop.seeksGround ? std::optional(stop.view.eye) : std::nullopt;
    world_.prepare(std::nullopt);
}

void Travel::seekGround() {
    const Vec3& eye = navigator_.camera().eye();
    if (eye != *groundless_) {
        groundless_.reset();
        return;
    }
    const Vec3 sky = eye + Vec3{0, kSkyHigh * kUnitsPerMeter, 0};
    const auto ground =
        hitWorld(world_, {sky, {0, -1, 0}}, {.farthest = 2 * kSkyHigh * kUnitsPerMeter});
    if (!ground) {
        return;
    }
    StageView view = navigator_.stageView();
    view.eye.y = sky.y - ground->distance + kOverGround * kUnitsPerMeter;
    navigator_.goTo(view);
    groundless_.reset();
}

bool Travel::update() {
    if (target_ && world_.isPrepared()) {
        arrive();
        return true;
    }
    if (groundless_) {
        seekGround();
        return !groundless_;
    }
    return false;
}

}  // namespace stageforge
