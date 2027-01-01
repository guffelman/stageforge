#include "scene/switches.hpp"

#include <algorithm>
#include <array>
#include <ranges>
#include <set>
#include <utility>

#include "courage/game/actor_settings.hpp"
#include "scene/level.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using stagekit::ActorSetting;
using stagekit::ActorSettings;
using Numbers = std::set<unsigned>;

constexpr std::string_view kGroup = "AND_SW2";
constexpr std::uint32_t kGroupParams = 0xFFFF0000;
constexpr std::array<std::int16_t, 3> kGroupAngle{255, 0, 255};
constexpr std::string_view kSwitch = "switch";
constexpr unsigned kStageSwitches = 192;
const ActorSetting kLampSwitch{"Shines when on", std::string(kSwitch), stagekit::ActorWord::Params,
                               0, 8};
constexpr std::array<std::pair<std::string_view, unsigned>, 3> kNumbered{
    {{kSwitch, kStageSwitches}, {"chest", 64}, {"taken", 128}}};

struct Watched {
    unsigned first = 0;
    unsigned count = 0;
};

bool isGroup(const Object& object) { return object.isActor() && object.name == kGroup; }

const ActorSetting& groupSetting(std::string_view label) {
    return *std::ranges::find(ActorSettings::known().of(kGroup), label, &ActorSetting::label);
}

const ActorSetting& firstWatched() { return groupSetting("First watched switch"); }
const ActorSetting& watchedCount() { return groupSetting("Switches to watch"); }

unsigned read(const ActorSetting& setting, const Object& object) {
    return setting.read(object.params, object.angle);
}

void write(const ActorSetting& setting, Object& object, unsigned value) {
    setting.write(object.params, object.angle, value);
}

void matchMode(Object& object, bool isConnected) {
    const auto& mode = ActorSettings::known().mode(object.name);
    if (!object.isActor() || !mode) {
        return;
    }
    const auto& changes = isConnected ? mode->connected : mode->alone;
    if (const auto found = changes.find(read(*mode->setting, object)); found != changes.end()) {
        write(*mode->setting, object, found->second);
    }
}

Watched watchedBy(const Object& group) {
    const unsigned count = read(watchedCount(), group);
    const unsigned first = read(firstWatched(), group);
    const bool isSet = count != watchedCount().unset() && first != firstWatched().unset();
    return isSet ? Watched{first, count} : Watched{};
}

const ActorSetting* triggerOf(const Object& object) {
    return object.isActor() ? ActorSettings::known().trigger(object.name) : nullptr;
}

const ActorSetting* waitOf(const Object& object) {
    if (object.isLamp()) {
        return &kLampSwitch;
    }
    return object.isActor() ? ActorSettings::known().wait(object.name) : nullptr;
}

std::optional<unsigned> numberOf(const ActorSetting* setting, const Object& object) {
    if (setting == nullptr || read(*setting, object) == setting->unset()) {
        return std::nullopt;
    }
    return read(*setting, object);
}

void addNumbers(const Object& object, std::string_view kind, Numbers& out) {
    if (!object.isActor()) {
        return;
    }
    for (const ActorSetting& setting : ActorSettings::known().of(object.name)) {
        if (setting.kind == kind) {
            out.insert(read(setting, object));
        }
    }
    if (kind == kSwitch && isGroup(object)) {
        const auto [first, count] = watchedBy(object);
        for (unsigned number = first; number < first + count; ++number) {
            out.insert(number);
        }
    }
}

Numbers usedNumbers(const Scene& scene, std::string_view kind) {
    Numbers out;
    for (const Object& object : std::views::values(scene.objects())) {
        addNumbers(object, kind, out);
    }
    return out;
}

unsigned freeRun(const Numbers& used, unsigned count, unsigned limit) {
    unsigned first = 0;
    for (const unsigned number : used) {
        if (number >= first + count) {
            break;
        }
        first = std::max(first, number + 1);
    }
    if (first + count > limit) {
        stagekit::fail("the stage has no {} numbers in a row left", count);
    }
    return first;
}

std::vector<Numbers> runsOf(const Numbers& numbers) {
    std::vector<Numbers> out;
    for (const unsigned number : numbers) {
        if (out.empty() || *out.back().rbegin() + 1 != number) {
            out.emplace_back();
        }
        out.back().insert(number);
    }
    return out;
}

}  // namespace

bool canWait(const Object& object) { return waitOf(object) != nullptr; }
bool canTrigger(const Object& object) { return triggerOf(object) != nullptr; }

SwitchBoard::Key SwitchBoard::keyOf(unsigned number, const Object& object) {
    return {number, number < kStageSwitches ? std::nullopt : std::optional(object.file)};
}

SwitchBoard::SwitchBoard(const Scene& scene) {
    for (const Object& object : std::views::values(scene.objects())) {
        if (const auto number = numberOf(triggerOf(object), object)) {
            triggers_[keyOf(*number, object)].push_back(&object);
        }
        if (const auto number = numberOf(waitOf(object), object)) {
            waits_[keyOf(*number, object)].push_back(&object);
        }
        if (isGroup(object)) {
            groups_.push_back(&object);
        }
    }
}

std::vector<const Object*> SwitchBoard::find(const Users& users, const Key& key) {
    const auto found = users.find(key);
    return found == users.end() ? std::vector<const Object*>{} : found->second;
}

const Object* SwitchBoard::groupOf(const Object& target) const {
    const auto number = numberOf(waitOf(target), target);
    if (!number) {
        return nullptr;
    }
    const auto direct = find(triggers_, keyOf(*number, target));
    const auto found =
        std::ranges::find_if(direct, [](const Object* one) { return isGroup(*one); });
    return found == direct.end() ? nullptr : *found;
}

std::vector<const Object*> SwitchBoard::sourcesOf(const Object& target) const {
    const auto number = numberOf(waitOf(target), target);
    if (!number) {
        return {};
    }
    std::vector<const Object*> out;
    for (const Object* source : find(triggers_, keyOf(*number, target))) {
        if (!isGroup(*source)) {
            out.push_back(source);
            continue;
        }
        const auto [first, count] = watchedBy(*source);
        for (unsigned watched = first; watched < first + count; ++watched) {
            const auto more = find(triggers_, keyOf(watched, *source));
            out.insert(out.end(), more.begin(), more.end());
        }
    }
    std::erase(out, &target);
    return out;
}

std::vector<ObjectId> SwitchBoard::sources(const Object& target) const {
    std::vector<ObjectId> out;
    for (const Object* source : sourcesOf(target)) {
        out.push_back(source->id);
    }
    return out;
}

std::vector<SwitchLink> SwitchBoard::links() const {
    std::vector<SwitchLink> out;
    for (const auto& [key, targets] : waits_) {
        for (const Object* target : targets) {
            for (const Object* source : sourcesOf(*target)) {
                out.push_back({source->id, target->id});
            }
        }
    }
    return out;
}

void SwitchBoard::requireFree(const Object& source) const {
    const auto number = numberOf(triggerOf(source), source);
    if (!number) {
        return;
    }
    if (find(triggers_, keyOf(*number, source)).size() > 1) {
        stagekit::fail("{} shares its switch with something else. Give it its own first",
                       source.name);
    }
    const bool isWatched = std::ranges::any_of(groups_, [&](const Object* group) {
        const auto [first, count] = watchedBy(*group);
        return *number >= first && *number < first + count;
    });
    if (isWatched) {
        stagekit::fail("{} is already part of another group of switches", source.name);
    }
}

void SwitchBoard::moveSource(const Object& source, unsigned number, Edited& edited) const {
    if (const auto old = numberOf(triggerOf(source), source)) {
        for (const Object* waiting : find(waits_, keyOf(*old, source))) {
            Object& follower = edited.try_emplace(waiting->id, *waiting).first->second;
            write(*waitOf(follower), follower, number);
        }
    }
    Object& moved = edited.try_emplace(source.id, source).first->second;
    write(*triggerOf(moved), moved, number);
}

unsigned SwitchBoard::openWithOne(const Object& source, unsigned free, Edited& edited) const {
    if (const auto number = numberOf(triggerOf(source), source)) {
        return *number;
    }
    moveSource(source, free, edited);
    return free;
}

unsigned SwitchBoard::openWithAll(const Object& target, const std::vector<const Object*>& sources,
                                  unsigned free, Object group, Edited& edited) const {
    const auto numberAt = [&](std::size_t index) {
        return numberOf(triggerOf(*sources[index]), *sources[index]);
    };
    const auto count = static_cast<unsigned>(sources.size());
    unsigned first = numberAt(0).value_or(kStageSwitches);
    bool inOrder = first + count <= kStageSwitches;
    for (unsigned index = 0; index < count; ++index) {
        inOrder = inOrder && numberAt(index) == first + index;
    }
    if (!inOrder) {
        first = free + 1;
        const auto known = sourcesOf(target);
        for (unsigned index = 0; index < count; ++index) {
            const Object& source = *sources[index];
            if (known.size() < 2 || std::ranges::find(known, &source) == known.end()) {
                requireFree(source);
            }
            moveSource(source, first + index, edited);
        }
    }
    if (group.name.empty()) {
        group.tag = level::kActorList;
        group.name = kGroup;
        group.params = kGroupParams;
        group.angle = kGroupAngle;
        group.position = target.position;
        group.file = target.file;
        write(*triggerOf(group), group, free);
    }
    write(watchedCount(), group, count);
    write(firstWatched(), group, first);
    const unsigned opens = read(*triggerOf(group), group);
    edited.insert_or_assign(group.id, std::move(group));
    return opens;
}

Change SwitchBoard::connect(Scene& scene, const Object& target,
                            const std::vector<ObjectId>& ids) const {
    if (!canWait(target)) {
        stagekit::fail("{} does not wait for a switch", target.name);
    }
    std::vector<const Object*> sources;
    for (const ObjectId id : ids) {
        const Object* source = scene.find(id);
        if (source == nullptr || !canTrigger(*source)) {
            stagekit::fail("{} does not turn a switch on", source ? source->name : "It");
        }
        sources.push_back(source);
    }
    const auto count = static_cast<unsigned>(sources.size());
    const unsigned free = freeRun(usedNumbers(scene, kSwitch), count + 1, kStageSwitches);
    const Object* group = groupOf(target);
    Edited edited{{target.id, target}};
    unsigned opens = waitOf(target)->unset();
    if (count == 1) {
        opens = openWithOne(*sources.front(), free, edited);
    } else if (count > 1) {
        Object joined;
        joined.id = group != nullptr ? group->id : scene.nextId();
        opens = openWithAll(target, sources, free, group != nullptr ? *group : joined, edited);
    }
    Object& opened = edited.at(target.id);
    write(*waitOf(opened), opened, opens);
    matchMode(opened, count > 0);
    Change out;
    for (const auto& [id, object] : edited) {
        if (const Object* before = scene.find(id)) {
            out.before.push_back(*before);
        }
        out.after.push_back(object);
    }
    const bool usedElsewhere =
        group != nullptr &&
        find(waits_, keyOf(read(*triggerOf(*group), *group), *group)).size() > 1;
    if (group != nullptr && count < 2 && !usedElsewhere) {
        out.before.push_back(*group);
    }
    return out;
}

void renumber(std::vector<Object>& added, const Scene& scene) {
    for (const auto& [kind, limit] : kNumbered) {
        Numbers used = usedNumbers(scene, kind);
        Numbers wanted;
        for (const Object& object : added) {
            addNumbers(object, kind, wanted);
        }
        wanted.erase(wanted.lower_bound(limit), wanted.end());
        std::map<unsigned, unsigned> moved;
        for (const Numbers& run : runsOf(wanted)) {
            const bool taken =
                std::ranges::any_of(run, [&](unsigned number) { return used.contains(number); });
            Numbers blocked = used;
            blocked.insert(wanted.begin(), wanted.end());
            const unsigned first =
                taken ? freeRun(blocked, static_cast<unsigned>(run.size()), limit) : *run.begin();
            for (const unsigned number : run) {
                moved[number] = first + number - *run.begin();
                used.insert(moved[number]);
            }
        }
        for (Object& object : added) {
            if (!object.isActor()) {
                continue;
            }
            for (const ActorSetting& setting : ActorSettings::known().of(object.name)) {
                const auto found = moved.find(read(setting, object));
                if (setting.kind == kind && found != moved.end()) {
                    write(setting, object, found->second);
                }
            }
        }
    }
}

}  // namespace stageforge
