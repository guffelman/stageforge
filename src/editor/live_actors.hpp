#pragma once

#include <chrono>
#include <cstdint>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "editor/live_creatures.hpp"

namespace stageforge {

[[nodiscard]] bool isActor(const Object& object);

class LiveActors {
public:
    LiveActors(Editor& editor, stagekit::GameLink& link)
        : editor_(editor), link_(link), creatures_(editor, link) {}

    void begin(const std::map<ObjectId, Object>& loaded);
    void end();
    void noteCreatures(const Scene& saved);
    void update();
    void show() const;
    [[nodiscard]] std::uint32_t liveId(ObjectId id) const;

private:
    using LiveId = std::uint32_t;
    using Clock = std::chrono::steady_clock;
    enum class State { Expected, Asked, Made, Listed, Gone, Refused };
    struct Entry {
        Object sent;
        State state = State::Expected;
        std::optional<LiveId> live;
        Clock::time_point found;
        Clock::time_point quietUntil;
        stagekit::Vec3 firstPlace;
        std::int16_t firstTurn = 0;
        std::int16_t turnOffset = 0;
        bool settled = false;
        bool walked = false;
    };

    [[nodiscard]] bool isLoaded(const Object& object) const;
    [[nodiscard]] bool isExpected(const Entry& entry) const;
    [[nodiscard]] bool isAsking(const std::string& name) const;
    [[nodiscard]] bool isElsewhere() const;
    [[nodiscard]] Entry* findPlaced(const stagekit::LiveActor& actor);
    [[nodiscard]] Entry* findMoved(const stagekit::LiveActor& actor);
    void keepListed();
    void match();
    void add(const stagekit::LiveActor& actor);
    static void find(Entry& entry, const stagekit::LiveActor& actor);
    void sendEdits();
    [[nodiscard]] bool changesWords(const Object& object) const;
    void send(ObjectId id, Entry& entry, const Object& object);
    void answer(ObjectId id, std::optional<LiveId> live);
    void sendRemovals();
    void applyLive();
    static void settle(Entry& entry, const stagekit::LiveActor& actor);
    void hideMissing();

    Editor& editor_;
    stagekit::GameLink& link_;
    LiveCreatures creatures_;
    std::map<ObjectId, Object> loaded_;
    std::map<ObjectId, Entry> entries_;
    std::map<LiveId, const stagekit::LiveActor*> actors_;
    std::set<LiveId> ignored_;
    unsigned visit_ = 0;
    unsigned heard_ = 0;
    unsigned revision_ = 0;
};

}  // namespace stageforge
