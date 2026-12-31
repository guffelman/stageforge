#include "world/map_layers.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <utility>

namespace stageforge {
namespace {

constexpr float kAnyHeight = 1e5F;
constexpr float kPixels = 900;

float roundTo(float value, float step) { return std::round(value / step) * step; }

MapLayers::Drawn drawnFrom(std::size_t layer, const std::vector<stagekit::LayerShape>& shapes,
                           float step, std::size_t limit) {
    MapLayers::Drawn out{.layer = layer, .shapes = {}};
    std::size_t points = 0;
    for (const stagekit::LayerShape& shape : shapes) {
        if (points >= limit) {
            out.hasMore = true;
            break;
        }
        MapLayers::Shape drawn{shape.id, {}, shape.closed};
        for (const stagekit::Vec3& at : shape.points) {
            const std::array<float, 2> point{roundTo(at.x, step), roundTo(at.z, step)};
            if (drawn.points.empty() || drawn.points.back() != point) {
                drawn.points.push_back(point);
            }
        }
        points += drawn.points.size();
        if (!drawn.points.empty()) {
            out.shapes.push_back(std::move(drawn));
        }
    }
    return out;
}

}  // namespace

void MapLayers::close() {
    hide();
    running_ = false;
}

void MapLayers::look(const MapBox& box) {
    if (!shown_ || box_ != box) {
        box_ = box;
        shown_ = true;
        ++revision_;
    }
}

void MapLayers::hide() {
    shown_ = false;
    drawn_.clear();
    readLayers_.clear();
    ++revision_;
}

void MapLayers::update() {
    if (running_ || !shown_) {
        return;
    }
    std::vector<std::size_t> on;
    for (std::size_t layer = 0; layer < layers_.size(); ++layer) {
        if (layers_.isOn(layer) && !isTooWide()) {
            on.push_back(layer);
        }
    }
    if (on == readLayers_ && (on.empty() || box_ == readBox_)) {
        return;
    }
    readLayers_ = on;
    readBox_ = box_;
    if (on.empty()) {
        drawn_.clear();
        ++revision_;
        return;
    }
    read(std::move(on));
}

void MapLayers::read(std::vector<std::size_t> layers) {
    running_ = true;
    std::vector<std::pair<std::size_t, std::string>> wanted;
    for (const std::size_t layer : layers) {
        wanted.emplace_back(layer, layers_.info(layer).id);
    }
    errands_.later(
        [this, wanted = std::move(wanted), box = box_](const stagekit::IWorlds& worlds) -> Finish {
            const stagekit::Bounds area{{box.west, -kAnyHeight, box.north},
                                        {box.east, kAnyHeight, box.south}};
            std::vector<Drawn> out;
            for (const auto& [layer, id] : wanted) {
                try {
                    out.push_back(drawnFrom(layer, worlds.layers()->read(id, area),
                                            std::fmax(box.side() / kPixels, 0.1F),
                                            kMostPoints / wanted.size()));
                } catch (const std::exception&) {
                    out.push_back({.layer = layer, .shapes = {}, .hasMore = true});
                }
            }
            return [this, out = std::move(out)]() mutable {
                running_ = false;
                drawn_ = std::move(out);
                ++revision_;
            };
        });
}

}  // namespace stageforge
