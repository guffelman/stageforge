#include "editor/live_actors.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "courage/level/exits.hpp"
#include "scene/level.hpp"
#include "scene/plants.hpp"

namespace stageforge {
namespace {

using stagekit::LiveActor;
using stagekit::Vec3;
using namespace std::chrono_literals;

constexpr float kSamePlace = 1;
constexpr int kSameTurn = 400;
constexpr auto kSettling = 1s;
constexpr auto kEcho = 250ms;

bool sameRecord(const Object& a, const Object& b) {
    return a.name == b.name && a.params == b.params && a.scale == b.scale && a.setId == b.setId;
}

bool sameActor(const Object& a, const Object& b) {
    return sameRecord(a, b) && a.position == b.position && a.angle == b.angle;
}

LiveActor toLive(const Object& object, int room) {
    const Object saved = object.asSaved();
    return {.name = object.name,
            .params = object.params,
            .setId = object.setId,
            .room = room,
            .position = saved.position,
            .angle = saved.angle,
            .scale = object.scale};
}

bool sameKind(const Object& object, const LiveActor& actor) {
    return object.name == actor.name && object.params == actor.params &&
           object.setId == actor.setId;
}

std::int16_t turnBetween(std::int16_t from, std::int16_t to) {
    return static_cast<std::int16_t>(to - from);
}

Object toObject(const LiveActor& actor) {
    Object out;
    out.tag = level::kActorList;
    out.name = actor.name;
    out.params = actor.params;
    out.position = actor.position;
    out.angle = actor.angle;
    out.setId = actor.setId;
    out.scale = actor.scale;
    out.onlyInGame = true;
    return out;
}

}  // namespace

bool isActor(const Object& object) {
    return !object.isOwn() && !object.isSpawn() && !object.isExitRow() && !object.isPathPoint() &&
           object.name != kPlayerName;
}

void LiveActors::begin(const std::map<ObjectId, Object>& loaded) {
    end();
    loaded_ = loaded;
    for (const auto& [id, object] : loaded_) {
        if (isActor(object)) {
            entries_[id].sent = object;
        }
    }
    creatures_.begin(loaded_);
}

void LiveActors::end() {
    ++visit_;
    heard_ = 0;
    entries_.clear();
    actors_.clear();
    ignored_.clear();
    editor_.hide({});
    editor_.clearPoses();
}

void LiveActors::noteCreatures(const Scene& saved) {
    moveCreatures(loaded_, saved);
    creatures_.note(loaded_);
}

void LiveActors::update() {
    const stagekit::LiveGame& game = link_.game();
    const Document& document = editor_.document();
    if (heard_ == game.actorsHeard && revision_ == document.revision()) {
        return;
    }
    heard_ = game.actorsHeard;
    actors_.clear();
    for (const LiveActor& actor : game.actors) {
        actors_[actor.id] = &actor;
    }
    if (isElsewhere()) {
        editor_.document().leaveGame();
        begin(std::exchange(loaded_, {}));
        return;
    }
    keepListed();
    match();
    sendEdits();
    sendRemovals();
    applyLive();
    hideMissing();
    revision_ = document.revision();
}

void LiveActors::show() const {
    creatures_.show();
    const auto& poses = link_.game().poses;
    for (const auto& [id, entry] : entries_) {
        if (entry.state != State::Listed) {
            continue;
        }
        if (const auto pose = poses.find(*entry.live); pose != poses.end()) {
            editor_.show(id, pose->second);
        }
    }
}

std::uint32_t LiveActors::liveId(ObjectId id) const {
    const auto entry = entries_.find(id);
    return entry == entries_.end() ? creatures_.liveId(id) : entry->second.live.value_or(0);
}

bool LiveActors::isLoaded(const Object& object) const {
    const auto layer = level::layerOf(object.tag);
    return isActor(object) && (!layer || static_cast<int>(*layer) == link_.game().layer);
}

bool LiveActors::isExpected(const Entry& entry) const {
    return entry.state == State::Expected && isLoaded(entry.sent);
}

bool LiveActors::isAsking(const std::string& name) const {
    return std::ranges::any_of(entries_, [&](const auto& item) {
        return item.second.state == State::Asked && item.second.sent.name == name;
    });
}

bool LiveActors::isElsewhere() const {
    bool listed = false;
    for (const auto& [id, entry] : entries_) {
        if (entry.state == State::Listed) {
            if (actors_.contains(*entry.live)) {
                return false;
            }
            listed = true;
        }
    }
    return listed;
}

LiveActors::Entry* LiveActors::findPlaced(const LiveActor& actor) {
    Entry* found = nullptr;
    for (auto& [id, entry] : entries_) {
        if (!isExpected(entry) || !actor.startsAt(entry.sent.position)) {
            continue;
        }
        if (entry.sent.name == actor.name) {
            return &entry;
        }
        if (entry.sent.position == actor.home) {
            found = &entry;
        }
    }
    return found;
}

LiveActors::Entry* LiveActors::findMoved(const LiveActor& actor) {
    const auto found = std::ranges::find_if(entries_, [&](const auto& item) {
        return isExpected(item.second) && sameKind(item.second.sent, actor);
    });
    return found != entries_.end() ? &found->second : nullptr;
}

void LiveActors::find(Entry& entry, const LiveActor& actor) {
    entry = {.sent = std::move(entry.sent),
             .state = State::Listed,
             .live = actor.id,
             .found = Clock::now(),
             .firstPlace = actor.position,
             .firstTurn = actor.angle[1]};
}

void LiveActors::keepListed() {
    for (auto item = entries_.begin(); item != entries_.end();) {
        auto& [id, entry] = *item;
        const auto actor = entry.live ? actors_.find(*entry.live) : actors_.end();
        const bool present = actor != actors_.end();
        if (entry.state == State::Made && present) {
            find(entry, *actor->second);
        } else if (entry.state == State::Listed && !present) {
            entry.state = State::Gone;
            entry.live.reset();
            if (entry.sent.onlyInGame) {
                editor_.document().forget(id);
                item = entries_.erase(item);
                continue;
            }
        }
        ++item;
    }
}

void LiveActors::match() {
    std::set<LiveId> known = ignored_;
    for (const auto& [id, entry] : entries_) {
        if (entry.live) {
            known.insert(*entry.live);
        }
    }
    std::vector<const LiveActor*> unplaced;
    for (const auto& [id, actor] : actors_) {
        if (known.contains(id) || isAsking(actor->name) || creatures_.claim(*actor)) {
            continue;
        }
        if (Entry* placed = findPlaced(*actor)) {
            find(*placed, *actor);
        } else {
            unplaced.push_back(actor);
        }
    }
    for (const LiveActor* actor : unplaced) {
        if (Entry* moved = findMoved(*actor)) {
            find(*moved, *actor);
        } else {
            add(*actor);
        }
    }
}

void LiveActors::add(const LiveActor& actor) {
    Object object = toObject(actor);
    object.id = editor_.document().nextId();
    object.file = editor_.document().fileOf(actor.room);
    editor_.document().applyLive({object});
    Entry& entry = entries_[object.id];
    entry.sent = std::move(object);
    find(entry, actor);
}

void LiveActors::sendEdits() {
    for (const auto& [id, object] : editor_.scene().objects()) {
        if (!isLoaded(object) || leadsNowhere(object, editor_.scene())) {
            continue;
        }
        const auto [place, isNew] = entries_.try_emplace(id);
        Entry& entry = place->second;
        const bool canChange = entry.state != State::Asked && entry.state != State::Expected;
        if (isNew || (canChange && !sameActor(entry.sent, object))) {
            send(id, entry, object);
        }
    }
}

bool LiveActors::changesWords(const Object& object) const {
    const auto loaded = loaded_.find(object.id);
    return loaded == loaded_.end() || loaded->second.angle[0] != object.angle[0] ||
           loaded->second.angle[2] != object.angle[2];
}

void LiveActors::send(ObjectId id, Entry& entry, const Object& object) {
    const bool onlyMoved = entry.live && object.onlyInGame && sameRecord(entry.sent, object);
    entry.sent = object;
    entry.state = State::Asked;
    const auto made = [this, id, visit = visit_](std::optional<LiveId> live) {
        if (visit == visit_) {
            answer(id, live);
        }
    };
    const auto room = editor_.view().roomOf(object);
    LiveActor actor = toLive(object, room ? static_cast<int>(*room) : link_.game().room);
    actor.id = entry.live.value_or(0);
    actor.wordsSet = changesWords(object);
    if (onlyMoved) {
        link_.moveActor(actor, made);
    } else if (entry.live) {
        link_.replaceActor(actor, made);
    } else {
        link_.addActor(actor, made);
    }
}

void LiveActors::answer(ObjectId id, std::optional<LiveId> live) {
    Entry& entry = entries_.at(id);
    entry.quietUntil = Clock::now() + kEcho;
    if (!live || live == entry.live) {
        entry.state = entry.live ? State::Listed : State::Refused;
        return;
    }
    if (entry.live) {
        ignored_.insert(*entry.live);
    }
    entry.live = live;
    entry.state = State::Made;
}

void LiveActors::sendRemovals() {
    std::erase_if(entries_, [&](const auto& item) {
        const auto& [id, entry] = item;
        if (entry.state == State::Asked || entry.state == State::Expected ||
            editor_.scene().find(id) != nullptr) {
            return false;
        }
        if (entry.live) {
            const LiveId live = *entry.live;
            ignored_.insert(live);
            link_.removeActor(live, [this, live, visit = visit_](std::optional<LiveId> removed) {
                if (!removed && visit == visit_) {
                    ignored_.erase(live);
                }
            });
        }
        return true;
    });
}

void LiveActors::applyLive() {
    const Document& document = editor_.document();
    const auto now = Clock::now();
    std::vector<Object> heard;
    for (auto& [id, entry] : entries_) {
        if (entry.state != State::Listed || now < entry.quietUntil || document.previews(id)) {
            continue;
        }
        const Object* object = editor_.scene().find(id);
        if (object == nullptr || !sameActor(entry.sent, *object)) {
            continue;
        }
        const LiveActor& actor = *actors_.at(*entry.live);
        entry.sent = *object;
        if (object->onlyInGame) {
            entry.sent.angle = actor.angle;
        } else {
            settle(entry, actor);
        }
        entry.sent.position = actor.position;
        if (entry.sent != *object) {
            heard.push_back(entry.sent);
        }
    }
    editor_.document().applyLive(heard);
}

void LiveActors::settle(Entry& entry, const LiveActor& actor) {
    Object& object = entry.sent;
    if (!object.saved) {
        object.saved = level::SavedPlace{object.position, object.angle, {}};
    }
    level::SavedPlace& saved = *object.saved;
    if (!entry.settled) {
        entry.turnOffset = turnBetween(saved.angle[1], actor.angle[1]);
        entry.walked = entry.walked ||
                       stagekit::length(actor.position - entry.firstPlace) > kSamePlace ||
                       std::abs(int{turnBetween(entry.firstTurn, actor.angle[1])}) > kSameTurn;
        entry.settled = Clock::now() - entry.found > kSettling;
        if (entry.settled && entry.walked) {
            entry.turnOffset = 0;
        } else if (entry.settled) {
            saved.offset = actor.position - saved.position;
        }
    }
    object.angle[1] = turnBetween(entry.turnOffset, actor.angle[1]);
}

void LiveActors::hideMissing() {
    std::set<int> rooms{link_.game().room};
    for (const auto& [id, actor] : actors_) {
        rooms.insert(actor->room);
    }
    std::set<ObjectId> missing = creatures_.hidden();
    for (const auto& [id, entry] : entries_) {
        const Object* object = editor_.scene().find(id);
        const bool absent = entry.state == State::Expected || entry.state == State::Gone;
        if (!absent || object == nullptr || isPlant(*object) || !isLoaded(*object)) {
            continue;
        }
        const auto room = editor_.view().roomOf(*object);
        if (!room || rooms.contains(static_cast<int>(*room))) {
            missing.insert(id);
        }
    }
    editor_.hide(std::move(missing));
}

}  // namespace stageforge
