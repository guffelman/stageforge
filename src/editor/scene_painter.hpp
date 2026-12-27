#pragma once

#include <array>
#include <set>
#include <vector>

#include "editor/scene_view.hpp"
#include "scene/instance.hpp"
#include "scene/switches.hpp"

namespace stageforge {

class ScenePainter {
public:
    ScenePainter(const Scene& scene, const SceneView& view) : scene_(scene), view_(view) {}

    [[nodiscard]] std::vector<InstanceGroup> groups(const std::set<ObjectId>& selected) const;
    [[nodiscard]] std::vector<Instance> markers() const;
    [[nodiscard]] std::vector<Instance> outline(const std::set<ObjectId>& selected) const;
    [[nodiscard]] std::vector<Instance> wires(const std::vector<SwitchLink>& links,
                                              const std::set<ObjectId>& selected) const;

private:
    [[nodiscard]] bool hasMarker(const Object& object) const;
    void addProbes(std::vector<Instance>& out) const;
    void addTrail(std::vector<Instance>& out) const;
    void addPaths(std::vector<Instance>& out) const;
    void addLampMarker(const Object& object, const std::array<float, 4>& tint,
                       std::vector<Instance>& out) const;
    void addMarker(const Object& object, const std::array<float, 4>& tint,
                   std::vector<Instance>& out) const;

    const Scene& scene_;
    const SceneView& view_;
};

}  // namespace stageforge
