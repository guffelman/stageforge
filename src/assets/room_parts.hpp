#pragma once

#include <map>
#include <optional>
#include <set>
#include <vector>

#include "scene/hit.hpp"
#include "scene/piece.hpp"
#include "stagekit/game/game_data.hpp"
#include "stagekit/stage/parts.hpp"

namespace stageforge {

// What a room draws, split where its triangles do not touch.
class RoomParts {
public:
    RoomParts(const stagekit::RoomAssets& assets, const stagekit::Placement& place);

    [[nodiscard]] Nearest<PartId> hit(const Ray& ray) const;
    [[nodiscard]] std::set<PartId> around(const PartId& part) const;
    [[nodiscard]] stagekit::Bounds bounds(const std::set<PartId>& parts) const;
    [[nodiscard]] stagekit::Model model(const std::set<PartId>& parts,
                                        const stagekit::Matrix& place) const;
    [[nodiscard]] stagekit::Collision collision(const std::set<PartId>& parts,
                                                const stagekit::Matrix& place) const;
    [[nodiscard]] const stagekit::Matrix& place() const { return place_; }

private:
    using Part = stagekit::shapes::Part;

    [[nodiscard]] const Part& find(const PartId& id) const;
    [[nodiscard]] const stagekit::Mesh& meshOf(const PartId& id, const Part& part) const {
        return models_.at(id.slot).meshes[part.mesh];
    }
    [[nodiscard]] std::optional<float> hitPart(const Ray& ray, const PartId& id,
                                               const Part& part) const;
    [[nodiscard]] std::vector<stagekit::Vec3> samples(const std::set<PartId>& parts) const;

    std::map<unsigned, stagekit::Model> models_;
    std::map<PartId, Part> parts_;
    stagekit::Collision collision_;
    stagekit::Matrix place_;
};

}  // namespace stageforge
