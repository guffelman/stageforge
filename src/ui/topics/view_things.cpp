#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>
#include <vector>

#include "scene/place.hpp"
#include "ui/topics/topics.hpp"
#include "ui/topics/view_point.hpp"
#include "world/live_things.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr float kReach = 100 * kUnitsPerMeter;
constexpr float kApart = 60;
constexpr std::size_t kMostShown = 24;

std::vector<ViewPoint> namelessIn(Editor& editor, const std::optional<Area>& area) {
    std::vector<ViewPoint> out;
    if (!area || !editor.world().isOpen()) {
        return out;
    }
    const WorldStream& stream = editor.world();
    const Camera& camera = editor.navigator().camera();
    const CameraView view = camera.view(area->aspect());
    for (const stagekit::Vec3& top :
         namelessNear(stream.live(), stream.models(), camera.eye(), kReach)) {
        const auto point = pointIn(view, *area, top);
        if (point && std::ranges::none_of(out, [&](const ViewPoint& other) {
                return std::hypot(other.left - point->left, other.top - point->top) < kApart;
            })) {
            out.push_back(*point);
        }
        if (out.size() == kMostShown) {
            break;
        }
    }
    return out;
}

}  // namespace

void addViewThings(const UiPorts& ui, Editor& editor, const std::optional<Area>& area) {
    ui.feed.watch([&] { return namelessIn(editor, area); },
                  [&] {
                      json things = json::array();
                      for (const ViewPoint& point : namelessIn(editor, area)) {
                          things.push_back({{"left", point.left}, {"top", point.top}});
                      }
                      return json{{"type", "viewThings"}, {"things", std::move(things)}};
                  });
}

}  // namespace stageforge
