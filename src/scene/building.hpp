#pragma once

#include <cstddef>
#include <map>
#include <set>
#include <span>
#include <string>
#include <vector>

#include "scene/level.hpp"
#include "scene/place.hpp"

namespace stageforge {

struct Building {
    ObjectId id = 0;
    std::size_t parts = 0;
    stagekit::Bounds bounds;
};

class OwnWholes {
public:
    explicit OwnWholes(const Scene& scene);
    [[nodiscard]] std::string nameFor(const std::string& whole);

private:
    std::set<std::string> taken_;
    std::map<std::string, std::string> names_;
    std::size_t next_ = 0;
};

[[nodiscard]] std::vector<ObjectId> partsOf(const Scene& scene, ObjectId id, bool whole);
[[nodiscard]] const Object* mainOf(std::span<const Object* const> pieces);
[[nodiscard]] Object carriedAlong(Object standIn, const Object& before, const Object& after);
[[nodiscard]] std::vector<Building> buildingsOf(const Scene& scene, const OpenPlace& open);
}  // namespace stageforge
