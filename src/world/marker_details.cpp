#include "world/marker_details.hpp"

#include <exception>
#include <utility>

namespace stageforge {

template <typename T, typename Read>
void MarkerDetails::read(std::optional<MarkerText<T>>& into, const std::string& id, Read read) {
    if (into && into->id == id) {
        return;
    }
    into.emplace().id = id;
    ++revision_;
    errands_.later([this, &into, id, read](const stagekit::IWorlds& worlds) -> Finish {
        MarkerText<T> found{.id = id, .isReading = false, .problem = {}, .content = {}};
        try {
            found.content = read(*worlds.markers(), id);
        } catch (const std::exception& error) {
            found.problem = error.what();
        }
        return [this, &into, found = std::move(found)]() mutable {
            if (into && into->id == found.id) {
                into = std::move(found);
                ++revision_;
            }
        };
    });
}

void MarkerDetails::show(const std::string* marker) {
    if (marker == nullptr || !sections_ || sections_->id != *marker) {
        closeScript();
    }
    if (marker != nullptr) {
        read(sections_, *marker, [](const stagekit::IWorldMarkers& source, const std::string& id) {
            return source.details(id);
        });
    } else if (sections_) {
        sections_.reset();
        ++revision_;
    }
}

void MarkerDetails::openScript(const std::string& id) {
    read(script_, id, [](const stagekit::IWorldMarkers& source, const std::string& script) {
        return source.script(script);
    });
}

void MarkerDetails::closeScript() {
    if (script_) {
        script_.reset();
        ++revision_;
    }
}

void MarkerDetails::close() { show(nullptr); }

}  // namespace stageforge
