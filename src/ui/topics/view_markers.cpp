#include <algorithm>
#include <cmath>
#include <optional>
#include <tuple>
#include <vector>

#include "ui/topics/marker_json.hpp"
#include "ui/topics/topics.hpp"
#include "ui/topics/view_point.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr float kReach = 250;
constexpr float kApart = 34;
constexpr std::size_t kMostShown = 24;

struct Placed {
    MarkerId marker = 0;
    float x = 0;
    float y = 0;
};

std::vector<Placed> placedIn(Editor& editor, const Area& area) {
    const OpenPlace& place = editor.world().place();
    const MarkerBook& book = editor.desk().markers();
    const Camera& camera = editor.navigator().camera();
    const CameraView view = camera.view(area.aspect());
    std::vector<MarkerId> wanted = book.near(place.inGame(camera.eye()), kReach);
    if (const auto& chosen = book.selected()) {
        wanted.insert(wanted.begin(), *chosen);
    }
    std::vector<Placed> out;
    for (const MarkerId marker : wanted) {
        const auto point = pointIn(view, area, place.inScene(book.list()->at(marker).position));
        if (out.size() >= kMostShown || !point) {
            continue;
        }
        const Placed now{marker, point->left, point->top};
        if (std::ranges::none_of(out, [&](const Placed& other) {
                return std::hypot(other.x - now.x, other.y - now.y) < kApart;
            })) {
            out.push_back(now);
        }
    }
    return out;
}

json viewMessage(Editor& editor, const std::optional<Area>& area) {
    json markers = json::array();
    if (area && editor.world().isOpen() && editor.desk().markers().list() != nullptr) {
        for (const Placed& placed : placedIn(editor, *area)) {
            json& row = markers.emplace_back(markerRow(editor.desk(), placed.marker));
            row["left"] = placed.x;
            row["top"] = placed.y;
        }
    }
    return {{"type", "viewMarkers"}, {"markers", std::move(markers)}};
}

}  // namespace

void addViewMarkers(const UiPorts& ui, Editor& editor, const std::optional<Area>& area) {
    ui.feed.watch(
        [&] {
            const Camera& camera = editor.navigator().camera();
            const stagekit::Vec3& eye = camera.eye();
            return std::tuple(eye.x, eye.y, eye.z, camera.yaw(), camera.pitch(), camera.lens(),
                              area ? area->width : 0, area ? area->height : 0,
                              editor.world().isOpen(), editor.desk().markers().mapRevision(),
                              editor.desk().shelf().revision());
        },
        [&] { return viewMessage(editor, area); });
}

}  // namespace stageforge
