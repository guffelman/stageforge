#pragma once

#include <cstdint>
#include <map>
#include <set>

#include "editor/editor.hpp"
#include "stagekit/link/game_link.hpp"

namespace stageforge {

void moveCreatures(std::map<ObjectId, Object>& loaded, const Scene& saved);

class LiveCreatures {
public:
    LiveCreatures(Editor& editor, const stagekit::GameLink& link) : editor_(editor), link_(link) {}

    void begin(const std::map<ObjectId, Object>& loaded);
    void note(const std::map<ObjectId, Object>& loaded);
    [[nodiscard]] bool claim(const stagekit::LiveActor& actor);
    void show() const;
    [[nodiscard]] std::uint32_t liveId(ObjectId id) const;
    [[nodiscard]] std::set<ObjectId> hidden() const;

private:
    struct Entry {
        Object placed;
        std::uint32_t live = 0;
    };

    [[nodiscard]] bool isUnchanged(const Entry& entry) const;

    Editor& editor_;
    const stagekit::GameLink& link_;
    std::map<ObjectId, Entry> entries_;
};

}  // namespace stageforge
