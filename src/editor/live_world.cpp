#include "editor/live_world.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <format>
#include <numbers>
#include <set>
#include <utility>

#include "scene/own_look.hpp"
#include "stagekit/utility/error.hpp"
#include "world/region_block.hpp"

namespace stageforge {
namespace {

using stagekit::GameAbility;
using stagekit::Vec3;
using namespace std::chrono_literals;

constexpr float kSameHour = 0.001F;
constexpr float kMinute = 1.0F / 60;
constexpr float kHalfTurn = 180;
constexpr float kLookAhead = 10 * kUnitsPerMeter;
constexpr float kLeastAcross = 0.001F;
constexpr auto kFedPause = 0ms;
constexpr auto kFollowPause = 50ms;
constexpr auto kIdlePause = 500ms;
constexpr auto kCoveredPause = 2000ms;
constexpr auto kCountPause = 1s;

Vec3 facingOf(const stagekit::GameView& view) {
    if (view.heading) {
        const float turn = *view.heading * std::numbers::pi_v<float> / kHalfTurn;
        return {std::sin(turn), 0, std::cos(turn)};
    }
    const Vec3 ahead = view.camera.target - view.camera.eye;
    const Vec3 across{ahead.x, 0, ahead.z};
    return stagekit::length(across) > kLeastAcross ? stagekit::normalized(across) : Vec3{0, 0, 1};
}

float headingOf(const Vec3& facing) {
    return std::atan2(facing.x, facing.z) * kHalfTurn / std::numbers::pi_v<float>;
}

bool isSame(const stagekit::CameraPose& one, const stagekit::CameraPose& other) {
    return one.eye == other.eye && one.target == other.target && one.fovY == other.fovY;
}

Stand standOf(const ShownThing& thing) { return {thing.position, thing.turn, thing.about->scale}; }

}  // namespace

bool LiveWorld::isHere() const {
    const auto& place = editor_.document().place();
    return link_.connected() && place != nullptr && place->name.game == playtest_.chosenGame().id();
}

void LiveWorld::update(bool isSeen) {
    watchGame();
    std::vector<Moment> moments = link_.takeMoments();
    if (!isHere()) {
        end();
        return;
    }
    if (!active_) {
        begin();
    }
    const auto now = MomentTrack::Clock::now();
    for (Moment& moment : moments) {
        track_.receive(std::move(moment), now);
    }
    track_.update(now);
    link_.setPause(!isSeen           ? kCoveredPause
                   : !track_.empty() ? kFedPause
                   : following()     ? kFollowPause
                                     : kIdlePause);
    const bool isNew = std::exchange(timesHeard_, link_.timesHeard()) != link_.timesHeard();
    sendChanges();
    if (isNew && link_.heard()->after >= skyTicket_) {
        hearSky(link_.heard()->view);
    }
    if (isNew || !track_.empty()) {
        follow(track_.empty() ? link_.heard()->view : track_.view());
    }
    edits_.update(editor_.document());
    showThings();
    if (steers() && !editor_.view().showsAsset()) {
        steer();
    }
}

void LiveWorld::watchGame() {
    if (std::exchange(launches_, playtest_.launches()) != playtest_.launches()) {
        edits_.launched(editor_.document());
    } else if (playtest_.game().state() == GameProcess::State::Stopped) {
        edits_.stopped();
    }
}

void LiveWorld::begin() {
    active_ = true;
    edits_.begin(editor_.document());
    skyTicket_ = 0;
    hour_.reset();
    strangeWeather_.clear();
    weather_.reset();
    followed_.reset();
    steered_.reset();
    hearSky(link_.heard()->view);
    follow(link_.heard()->view);
}

void LiveWorld::end() {
    if (std::exchange(active_, false)) {
        if (steers()) {
            link_.releaseCamera();
        }
        restoreLens();
        player_.reset();
        track_.clear();
        leftOut_ = 0;
        editor_.world().setLive({});
        edits_.end();
        stands_ += editor_.document().leaveStands() ? 1 : 0;
    }
    if (!link_.connected()) {
        mode_ = CameraMode::Follow;
    }
}

void LiveWorld::setMode(CameraMode mode) {
    if (mode == mode_) {
        return;
    }
    if (steers()) {
        link_.releaseCamera();
    }
    restoreLens();
    mode_ = mode;
    followed_.reset();
    steered_.reset();
}

void LiveWorld::restoreLens() {
    if (const auto lens = std::exchange(lens_, std::nullopt)) {
        editor_.navigator().camera().setLens(*lens);
    }
}

void LiveWorld::sendChanges() {
    const auto& weathers = editor_.document().place()->weathers;
    const float hour = editor_.navigator().hour();
    const std::size_t weather = editor_.view().weather();
    GameWish wish;
    if (hour_ && std::fabs(hour - *hour_) > kSameHour) {
        hour_ = hour;
        if (can(GameAbility::Hour)) {
            wish.hour = hour;
        }
    }
    if (weather_ && weather != *weather_ && weather < weathers.size()) {
        weather_ = weather;
        if (can(GameAbility::Weather)) {
            wish.weather = weathers[weather].name;
        }
    }
    if (wish.hour || wish.weather) {
        skyTicket_ = link_.ask(wish);
    }
}

void LiveWorld::hearSky(const stagekit::GameView& view) {
    if (!hour_ || std::fabs(view.hour - *hour_) >= kMinute) {
        hour_ = view.hour;
        editor_.navigator().setHour(view.hour);
    }
    const auto& weathers = editor_.document().place()->weathers;
    const auto found = std::ranges::find(weathers, view.weather, &stagekit::Weather::name);
    strangeWeather_ = found == weathers.end() ? view.weather : std::string();
    if (found != weathers.end()) {
        editor_.setWeather(static_cast<std::size_t>(found - weathers.begin()));
    } else if (!strangeWeather_.empty() && toldWeathers_.insert(strangeWeather_).second) {
        playtest_.note(std::format("The game's weather {} is not known here, the map keeps its own",
                                   strangeWeather_));
    }
    weather_ = editor_.view().weather();
}

void LiveWorld::follow(const stagekit::GameView& view) {
    player_ = editor_.document().place()->inScene(view.player);
    if (following() && !editor_.view().showsAsset()) {
        moveCamera(view);
    }
}

LiveThing LiveWorld::liveThing(const ShownThing& thing) const {
    const stagekit::GameThing& about = *thing.about;
    const stagekit::PlacedObject placed{.position = thing.position,
                                        .turn = thing.turn,
                                        .scale = about.scale,
                                        .paletteRow = about.paletteRow};
    return {.model = {about.model, about.variation},
            .kind = about.kind,
            .object = about.object,
            .stand = standOf(thing),
            .place = placeOf(placed, *editor_.document().place()),
            .look = ownLook(placed)};
}

void LiveWorld::showThings() {
    Document& document = editor_.document();
    std::set<ObjectId> known;
    std::vector<LiveThing> things;
    things.reserve(track_.things().size());
    for (const ShownThing& thing : track_.things()) {
        if (const auto id = document.named(thing.about->object)) {
            stands_ += document.standAt(*id, standOf(thing)) ? 1 : 0;
            known.insert(*id);
        } else {
            things.push_back(liveThing(thing));
        }
    }
    stands_ += document.leaveStands(known) ? 1 : 0;
    editor_.world().setLive(things);
    if (const auto now = MomentTrack::Clock::now(); now - counted_ >= kCountPause) {
        counted_ = now;
        leftOut_ = track_.leftOut();
    }
}

void LiveWorld::moveCamera(const stagekit::GameView& view) {
    const OpenPlace& place = *editor_.document().place();
    Camera& camera = editor_.navigator().camera();
    if (mode_ == CameraMode::Game) {
        if (!lens_) {
            lens_ = camera.lens();
        }
        camera.aim(place.inScene(view.camera.eye), place.inScene(view.camera.target));
        camera.setLens(view.camera.fovY);
        return;
    }
    if (followed_) {
        camera.shift(*player_ - *followed_);
    } else {
        const auto behind = cameraBehind(*player_, facingOf(view), kUnitsPerMeter);
        camera.aim(behind.eye, behind.target);
    }
    followed_ = player_;
}

stagekit::CameraPose LiveWorld::pose() const {
    const OpenPlace& place = *editor_.document().place();
    const Camera& camera = editor_.navigator().camera();
    return {place.inGame(camera.eye()), place.inGame(camera.eye() + camera.forward() * kLookAhead),
            camera.lens()};
}

void LiveWorld::steer() {
    if (const stagekit::CameraPose now = pose(); !steered_ || !isSame(*steered_, now)) {
        steered_ = now;
        link_.ask({.camera = now});
    }
}

void LiveWorld::placePlayer() {
    if (!active_) {
        stagekit::fail("the running game is not connected to this place");
    }
    const StartPoint start = editor_.startPoint();
    link_.ask({.player = PlayerSpot{start.position, headingOf(start.facing)}});
}

void LiveWorld::freeze(bool on) {
    if (can(GameAbility::Freeze)) {
        link_.freeze(on);
    }
}

void LiveWorld::advance() {
    if (can(GameAbility::Advance)) {
        link_.advance();
    }
}

}  // namespace stageforge
