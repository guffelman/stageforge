#include "editor/live_stage.hpp"

#include <algorithm>
#include <cmath>
#include <ranges>
#include <utility>

#include "courage/level/exits.hpp"
#include "scene/level.hpp"
#include "stagekit/utility/angles.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using stagekit::Vec3;
using namespace std::chrono_literals;

constexpr float kSamePlace = 1;
constexpr float kSameHour = 0.001F;
constexpr auto kPlayerDelay = 250ms;
constexpr auto kClockDelay = 500ms;
constexpr auto kPointsDelay = 100ms;
constexpr Vec3 kCameraFrom{0, 350, 600};

bool canKeep(const Object* object) {
    if (object->name == kPlayerName) {
        return false;
    }
    return object->onlyInGame ||
           (object->saved && stagekit::length(object->position - object->saved->position -
                                              object->saved->offset) > kSamePlace);
}

bool isLivePoint(const Object& object) {
    return object.path && object.tag == level::kRoomPointList;
}

std::map<ObjectId, Object> withoutActors(std::map<ObjectId, Object> objects, const Scene& scene) {
    std::erase_if(objects, [&](const auto& item) {
        return (isActor(item.second) && !leadsNowhere(item.second, scene)) ||
               item.second.name == kPlayerName || isLivePoint(item.second);
    });
    return objects;
}

}  // namespace

bool LiveStage::isHere() const {
    const stagekit::LiveGame& game = link_.game();
    return link_.connected() && game.player && editor_.scene().stage() == game.stage &&
           !game.stage.empty();
}

void LiveStage::update() {
    if (!isHere()) {
        end();
        openGameStage();
        return;
    }
    if (!active_ || visits_ != link_.visits()) {
        begin();
    }
    const stagekit::LiveGame& game = link_.game();
    if (game.actors.empty() || game.layer < 0 || game.room < 0) {
        return;
    }
    actors_.update();
    actors_.show();
    editor_.setFlags(game.flags);
    editor_.showBaked(matchesGame());
    followPlayer();
    showPlayer();
    showLayer();
    followClock();
    watchSelected();
    sendPoints();
    if (!editor_.view().showsAsset()) {
        camera_.update();
    }
}

void LiveStage::begin() {
    active_ = true;
    visits_ = link_.visits();
    opening_.clear();
    editor_.useModFiles();
    hour_ = -1;
    layer_ = -1;
    watched_ = 0;
    editor_.document().leaveGame();
    if (loadedStage_ != editor_.scene().stage()) {
        noteLoaded();
        player_ = 0;
    }
    points_.clear();
    for (const auto& [id, object] : loaded_) {
        if (isLivePoint(object)) {
            points_.emplace(id, object);
        }
    }
    pointsSeen_ = 0;
    actors_.begin(loaded_);
    camera_.restart();
}

void LiveStage::end() {
    if (std::exchange(active_, false)) {
        actors_.end();
        editor_.setFlags(std::nullopt);
        editor_.showBaked(false);
        editor_.document().leaveGame();
    }
    if (!link_.connected()) {
        camera_.setMode(CameraMode::Follow);
    }
}

void LiveStage::openGameStage() {
    const stagekit::LiveGame& game = link_.game();
    if (!camera_.follows() || !game.player || game.stage == editor_.scene().stage() ||
        game.stage == opening_ || editor_.document().unsaved()) {
        return;
    }
    opening_ = game.stage;
    editor_.open(game.stage);
}

void LiveStage::noteLoaded() {
    const Document& document = editor_.document();
    loadedStage_ = document.scene().stage();
    const bool hasMod = link_.hasMod(document.project().info().mod.id);
    const Scene scene = hasMod ? document.savedScene() : document.original();
    loaded_ = scene.objects();
}

void LiveStage::noteCreatures() {
    const Scene saved = editor_.document().savedScene();
    moveCreatures(loaded_, saved);
    actors_.noteCreatures(saved);
}

void LiveStage::showLayer() {
    if (const int layer = link_.game().layer; layer != layer_) {
        layer_ = layer;
        editor_.navigator().showLayer(static_cast<unsigned>(layer));
    }
}

void LiveStage::followPlayer() {
    if (editor_.document().previews(player_)) {
        return;
    }
    const Object* player = editor_.scene().find(player_);
    const bool moved = player != nullptr && (player->position != sentPlayer_.position ||
                                             player->angle[1] != sentPlayer_.angle);
    const auto now = Clock::now();
    if (moved) {
        sentPlayer_ = {.position = player->position, .angle = player->angle[1]};
        link_.placePlayer(sentPlayer_.position, sentPlayer_.angle);
        playerSent_ = now;
    } else if (now - playerSent_ > kPlayerDelay) {
        hearPlayer(*link_.game().player);
    }
}

void LiveStage::hearPlayer(const stagekit::LivePlayer& player) {
    sentPlayer_ = {.position = player.position, .angle = player.angle};
    if (player_ == 0) {
        player_ = editor_.document().nextId();
    }
    Object object;
    object.id = player_;
    object.file = editor_.document().fileOf(-1);
    object.tag = level::kActorList;
    object.name = kPlayerName;
    object.position = player.position;
    object.angle[1] = player.angle;
    object.onlyInGame = true;
    editor_.document().applyLive({object});
}

void LiveStage::showPlayer() {
    const auto& poses = link_.game().poses;
    if (const auto pose = poses.find(link_.game().player->id); pose != poses.end()) {
        editor_.show(player_, pose->second);
    }
}

void LiveStage::followClock() {
    const auto now = std::chrono::steady_clock::now();
    const float shown = editor_.navigator().hour();
    if (hour_ >= 0 && std::fabs(shown - hour_) > kSameHour) {
        link_.setHour(shown);
        hour_ = shown;
        hourSent_ = now;
    } else if (now - hourSent_ > kClockDelay) {
        hour_ = link_.game().hour;
        editor_.navigator().setHour(hour_);
    }
}

void LiveStage::watchSelected() {
    const Object* object = editor_.selection().only();
    std::uint32_t wanted = 0;
    if (object != nullptr) {
        wanted = object->id == player_ ? link_.game().player->id : actors_.liveId(object->id);
    }
    if (wanted != watched_) {
        watched_ = wanted;
        link_.watch(wanted);
    }
}

void LiveStage::sendPoints() {
    const auto now = Clock::now();
    const unsigned revision = editor_.document().revision();
    if (revision == pointsSeen_ || now - pointsSent_ < kPointsDelay) {
        return;
    }
    pointsSeen_ = revision;
    pointsSent_ = now;
    for (auto& [id, sent] : points_) {
        const Object* object = editor_.scene().find(id);
        if (object == nullptr || *object == sent) {
            continue;
        }
        sent = *object;
        const auto room = editor_.view().roomOf(sent);
        link_.setPoint({.room = room ? static_cast<int>(*room) : -1,
                        .path = sent.path->path,
                        .point = sent.path->point,
                        .values = sent.params,
                        .position = sent.position});
    }
}

void LiveStage::freeze(bool on) { link_.freeze(on); }

void LiveStage::placePlayer() {
    if (!active_) {
        stagekit::fail("the game is somewhere else");
    }
    const StartPoint start = editor_.startPoint();
    link_.placePlayer(start.position, stagekit::headingOf(start.facing));
}

StartPoint LiveStage::startPoint() const {
    const auto player = active_ && camera_.follows() ? playerPoint() : std::nullopt;
    return player ? *player : editor_.startPoint();
}

std::optional<StartPoint> LiveStage::playerPoint() const {
    const stagekit::LiveGame& game = link_.game();
    if (!link_.connected() || !game.player || game.room < 0) {
        return std::nullopt;
    }
    StartPoint out{.room = static_cast<unsigned>(game.room),
                   .layer = static_cast<unsigned>(std::max(0, game.layer)),
                   .position = game.player->position,
                   .facing = stagekit::facingOf(game.player->angle),
                   .hour = game.hour};
    if (editor_.document().place() != nullptr) {
        out.camera = game.camera.value_or(cameraBehind(out.position, out.facing, 1));
    }
    return out;
}

bool LiveStage::matchesGame() const {
    const auto isBuilt = [](const Object& object) {
        return object.isOwn() && !object.isCreature();
    };
    const auto& objects = editor_.scene().objects();
    const auto isSame = [&](const auto& item) {
        const auto found = loaded_.find(item.first);
        return !isBuilt(item.second) || (found != loaded_.end() && found->second == item.second);
    };
    const auto count = [&](const auto& all) {
        return std::ranges::count_if(all | std::views::values, isBuilt);
    };
    return std::ranges::all_of(objects, isSame) && count(objects) == count(loaded_);
}

bool LiveStage::canKeepPlace() const {
    return active_ && std::ranges::any_of(editor_.selection().objects(), canKeep);
}

void LiveStage::keepPlace() {
    std::vector<Object> after;
    for (const Object* object : editor_.selection().objects()) {
        if (!canKeep(object)) {
            continue;
        }
        Object& kept = after.emplace_back(*object);
        if (kept.onlyInGame && !editor_.view().roomOf(kept)) {
            kept.file = editor_.document().fileOf(link_.game().room);
        }
        const Vec3 offset = kept.saved ? kept.saved->offset : Vec3{};
        kept.saved = level::SavedPlace{kept.position - offset, kept.angle, offset};
        kept.onlyInGame = false;
    }
    if (!after.empty()) {
        editor_.document().edit(after);
    }
}

bool LiveStage::needsReload() const {
    return active_ && withoutActors(loaded_, editor_.scene()) !=
                          withoutActors(editor_.scene().objects(), editor_.scene());
}

void LiveStage::reload() {
    const stagekit::LiveGame& game = link_.game();
    stagekit::StartPlace place{.stage = game.stage,
                               .room = static_cast<unsigned>(std::max(0, game.room)),
                               .layer = static_cast<unsigned>(std::max(0, game.layer)),
                               .position = game.player->position,
                               .angle = game.player->angle,
                               .hour = game.hour};
    place.camera =
        game.camera.value_or(stagekit::CameraPose{place.position + kCameraFrom, place.position});
    link_.go(place);
}

}  // namespace stageforge
