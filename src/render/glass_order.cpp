#include "render/glass_order.hpp"

#include <algorithm>
#include <cmath>
#include <functional>

namespace stageforge {
namespace {

constexpr float kExactReach = 4000;
constexpr float kFarStep = 1.08F;

float stepped(float distance) {
    if (distance <= kExactReach) {
        return distance;
    }
    const float steps = std::ceil(std::log(distance / kExactReach) / std::log(kFarStep));
    return kExactReach * std::pow(kFarStep, steps);
}

}  // namespace

void GlassOrder::add(const Mesh& mesh, const Instance& instance, const stagekit::Bounds& bounds,
                     float sight) {
    if (!mesh.hasGlass()) {
        return;
    }
    const stagekit::Matrix place(instance.place);
    const float radius = stagekit::length(bounds.size()) * 0.5F *
                         std::max({stagekit::length(place.direction({1, 0, 0})),
                                   stagekit::length(place.direction({0, 1, 0})),
                                   stagekit::length(place.direction({0, 0, 1}))});
    if (!camera_.sees(place.point(bounds.center()), radius)) {
        return;
    }
    const float away = stagekit::length(place.point({}) - camera_.eye);
    const std::size_t at = placed_.size();
    placed_.push_back(instance);
    for (std::uint32_t batch = 0; batch < mesh.batches().size(); ++batch) {
        const PropFinish& finish = mesh.batches()[batch].finish;
        if (finish.layer == Layer::Glass &&
            mesh.bandsOf(mesh.batches()[batch].step, sight).shows(away)) {
            const float distance = stagekit::length(place.point(finish.middle) - camera_.eye);
            panes_.push_back({stepped(distance), &mesh, batch, at, sight});
        }
    }
}

std::vector<GlassDraw> GlassOrder::finish(std::vector<Instance>& instances) {
    std::ranges::sort(panes_, [](const Pane& a, const Pane& b) {
        if (a.distance != b.distance) {
            return a.distance > b.distance;
        }
        if (a.mesh != b.mesh) {
            return std::less{}(a.mesh, b.mesh);
        }
        return a.batch != b.batch ? a.batch < b.batch : a.sight < b.sight;
    });
    std::vector<GlassDraw> out;
    float sight = 0;
    for (const Pane& pane : panes_) {
        if (out.empty() || out.back().mesh != pane.mesh || out.back().batch != pane.batch ||
            sight != pane.sight) {
            sight = pane.sight;
            out.push_back({pane.mesh, pane.batch, static_cast<std::uint32_t>(instances.size()), 0,
                           pane.mesh->bandsOf(pane.mesh->batches()[pane.batch].step, sight)});
        }
        ++out.back().instanceCount;
        instances.push_back(placed_[pane.instance]);
    }
    return out;
}

}  // namespace stageforge
