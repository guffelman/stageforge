#pragma once

#include <optional>
#include <string>

#include "editor/selection.hpp"
#include "editor/travel.hpp"
#include "editor/world_objects.hpp"

namespace stageforge {

class ObjectSeeker {
public:
    struct Sought {
        std::string region;
        std::string id;
        bool whole = false;
    };

    ObjectSeeker(WorldObjects& objects, Selection& selection)
        : objects_(objects), selection_(selection) {}

    void seek(Sought sought) { sought_ = std::move(sought); }
    void cancel() { sought_.reset(); }
    void update(const Travel& travel);

    [[nodiscard]] bool seeking() const { return sought_.has_value(); }

private:
    WorldObjects& objects_;
    Selection& selection_;
    std::optional<Sought> sought_;
};

}  // namespace stageforge
