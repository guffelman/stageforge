#include "world/layer_stream.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <numbers>
#include <ranges>
#include <set>
#include <tuple>
#include <utility>

namespace stageforge {
namespace {

using stagekit::Bounds;
using stagekit::Matrix;
using stagekit::Vec3;

constexpr float kCellShare = 0.4F;
constexpr float kLeastCell = 40;
constexpr float kKeptShare = 1.3F;
constexpr float kAnyHeight = 1e5F;
constexpr std::size_t kMostRunning = 3;
constexpr float kRedraw = 4000;
constexpr float kPointRedraw = 25;
constexpr float kPointShare = 0.016F;
constexpr float kPointMost = 60;
constexpr float kPointHeight = 1;
constexpr float kPointLift = 3;
constexpr float kApartShare = 0.045F;
constexpr float kLeastApart = 25;
constexpr float kLineHalf = 6;
constexpr float kLineShare = 0.0016F;
constexpr float kLineHeight = 6;
constexpr float kReach = 0.012F;
constexpr float kChosenLine = 1.25F;
constexpr float kChosenPoint = 1.8F;
constexpr std::array<float, 4> kChosen{1, 0.86F, 0.25F, kSolidMode};

float across(const Vec3& a, const Vec3& b) { return std::hypot(a.x - b.x, a.z - b.z); }

float pointHalf(const Vec3& at, const Vec3& eye) {
    return std::fmin(stagekit::length(at - eye) * kPointShare, kPointMost);
}

Instance flatBar(const Vec3& middle, const Vec3& along, const Vec3& side,
                 const std::array<float, 4>& tint) {
    return {Matrix(side, {0, kPointHeight, 0}, along, middle).cells(), tint};
}

void addPoint(const Vec3& at, std::optional<float> heading, float half,
              const std::array<float, 4>& tint, std::vector<Instance>& out) {
    const float turn = heading.value_or(0) * std::numbers::pi_v<float> / 180;
    const Vec3 ahead{std::sin(turn), 0, std::cos(turn)};
    const Vec3 side{ahead.z, 0, -ahead.x};
    const Vec3 middle = at + Vec3{0, kPointLift, 0};
    out.push_back(flatBar(middle, ahead * (half * 0.45F), side * (half * 0.45F), tint));
    if (!heading) {
        return;
    }
    for (const float way : {-1.0F, 1.0F}) {
        const Vec3 along = (ahead - side * way) * (half * 0.35F);
        const Vec3 across = (ahead + side * way) * (half * 0.12F);
        out.push_back(flatBar(middle + ahead * (half * 0.85F) + side * (way * half * 0.35F), along,
                              across, tint));
    }
}

Instance barBetween(const Vec3& a, const Vec3& b, float half, const std::array<float, 4>& tint) {
    const Vec3 along = (b - a) * 0.5F;
    Vec3 side = stagekit::cross({0, 1, 0}, along);
    side = stagekit::length(side) > 0 ? stagekit::normalized(side) : Vec3{1, 0, 0};
    const Vec3 up = stagekit::normalized(stagekit::cross(along, side));
    return {Matrix(side * half, up * kLineHeight, along, (a + b) * 0.5F).cells(), tint};
}

float lineHalf(const Vec3& a, const Vec3& b, const Vec3& eye) {
    const Vec3 along = b - a;
    const float length = stagekit::dot(along, along);
    const float share =
        length > 0 ? std::clamp(stagekit::dot(eye - a, along) / length, 0.0F, 1.0F) : 0;
    return std::fmax(kLineHalf, stagekit::length(a + along * share - eye) * kLineShare);
}

float gapToBar(const Ray& ray, const Vec3& a, const Vec3& b, float& along) {
    const Vec3 line = b - a;
    const Vec3 from = ray.origin - a;
    const float dd = stagekit::dot(ray.direction, ray.direction);
    const float dl = stagekit::dot(ray.direction, line);
    const float ll = stagekit::dot(line, line);
    const float df = stagekit::dot(ray.direction, from);
    const float lf = stagekit::dot(line, from);
    const float across = dd * ll - dl * dl;
    float share = across > 1e-6F ? (dd * lf - dl * df) / across : 0;
    share = ll > 0 ? std::clamp(share, 0.0F, 1.0F) : 0;
    along = std::fmax((dl * share - df) / dd, 0.0F);
    return stagekit::length(ray.at(along) - (a + line * share));
}

}  // namespace

void LayerStream::open(std::shared_ptr<const OpenPlace> place) {
    place_ = std::move(place);
    layers_.assign(place_->world->layers.size(), {});
    for (std::size_t at = 0; at < layers_.size(); ++at) {
        const float sight = place_->world->layers[at].farthest;
        layers_[at].sight = sight > 0 ? sight : kUsualSight;
        layers_[at].side = std::fmax(layers_[at].sight * kCellShare, kLeastCell);
    }
    stale_ = true;
    ++revision_;
}

void LayerStream::close() {
    place_.reset();
    layers_.clear();
    selected_.reset();
    drawn_.clear();
    drawnFrom_.reset();
    points_.clear();
    marks_.clear();
    pointsFrom_.reset();
    ++revision_;
}

void LayerStream::turn(std::size_t layer, bool on) {
    Layer& at = layers_.at(layer);
    if (at.on == on) {
        return;
    }
    at.on = on;
    if (!on) {
        at.cells.clear();
        at.shapes.clear();
        at.problem.clear();
        if (selected_ && selected_->layer == layer) {
            selected_.reset();
        }
    }
    stale_ = true;
    ++revision_;
}

void LayerStream::look(const Vec3& eye) {
    eye_ = eye;
    for (std::size_t layer = 0; layer < layers_.size(); ++layer) {
        if (layers_[layer].on) {
            choose(layer);
        }
    }
}

void LayerStream::choose(std::size_t layer) {
    Layer& at = layers_[layer];
    const Vec3 eye = place_->inGame(eye_);
    const auto cellOf = [&](float value) { return static_cast<int>(std::floor(value / at.side)); };
    const auto distanceTo = [&](const CellId& cell) {
        const float x = static_cast<float>(cell[0]) * at.side;
        const float z = static_cast<float>(cell[1]) * at.side;
        return std::hypot(std::max({x - eye.x, eye.x - x - at.side, 0.0F}),
                          std::max({z - eye.z, eye.z - z - at.side, 0.0F}));
    };
    for (auto cell = at.cells.begin(); cell != at.cells.end();) {
        if (cell->second.ready && distanceTo(cell->first) > at.sight * kKeptShare) {
            drop(at, cell->second);
            cell = at.cells.erase(cell);
            stale_ = true;
            ++revision_;
        } else {
            ++cell;
        }
    }
    std::vector<std::pair<float, CellId>> missing;
    for (int z = cellOf(eye.z - at.sight); z <= cellOf(eye.z + at.sight); ++z) {
        for (int x = cellOf(eye.x - at.sight); x <= cellOf(eye.x + at.sight); ++x) {
            const float distance = distanceTo({x, z});
            if (distance <= at.sight && !at.cells.contains({x, z})) {
                missing.emplace_back(distance, CellId{x, z});
            }
        }
    }
    std::ranges::sort(missing);
    for (const auto& [distance, cell] : missing) {
        if (at.running >= kMostRunning) {
            break;
        }
        read(layer, cell);
    }
}

void LayerStream::read(std::size_t layer, const CellId& cell) {
    Layer& at = layers_[layer];
    ++at.running;
    at.cells[cell] = {};
    const float x = static_cast<float>(cell[0]) * at.side;
    const float z = static_cast<float>(cell[1]) * at.side;
    const Bounds box{{x, -kAnyHeight, z}, {x + at.side, kAnyHeight, z + at.side}};
    errands_.later(
        [this, layer, cell, box, id = info(layer).id](const stagekit::IWorlds& worlds) -> Finish {
            Read out;
            try {
                out.shapes = worlds.layers()->read(id, box);
            } catch (const std::exception& error) {
                out.problem = error.what();
            }
            return [this, layer, cell, out = std::move(out)]() mutable {
                receive(layer, cell, std::move(out));
            };
        });
}

void LayerStream::receive(std::size_t layer, const CellId& cell, Read read) {
    Layer& at = layers_[layer];
    --at.running;
    if (!read.problem.empty()) {
        at.problem = std::move(read.problem);
    }
    const auto found = at.cells.find(cell);
    if (found == at.cells.end() || found->second.ready) {
        return;
    }
    found->second.ready = true;
    for (stagekit::LayerShape& shape : read.shapes) {
        if (shape.points.empty()) {
            continue;
        }
        const auto [known, isNew] = at.shapes.try_emplace(shape.id);
        ++known->second.holders;
        found->second.shapes.push_back(shape.id);
        if (isNew) {
            for (const Vec3& point : shape.points) {
                known->second.points.push_back(place_->inScene(point));
                known->second.bounds.add(known->second.points.back());
            }
            known->second.about = std::move(shape);
        }
    }
    stale_ = true;
    ++revision_;
}

void LayerStream::drop(Layer& layer, const Cell& cell) {
    for (const std::string& id : cell.shapes) {
        if (const auto shape = layer.shapes.find(id); --shape->second.holders == 0) {
            layer.shapes.erase(shape);
        }
    }
}

std::vector<LayerStream::Near> LayerStream::near(std::size_t layer) const {
    std::vector<Near> out;
    for (const auto& [id, shape] : layers_.at(layer).shapes) {
        const Vec3 off = shape.bounds.center() - eye_;
        out.push_back({&shape.about, stagekit::length(off) / kUnitsPerMeter});
    }
    std::ranges::sort(out, {}, &Near::distance);
    return out;
}

std::size_t LayerStream::count(std::size_t layer) const { return layers_.at(layer).shapes.size(); }

void LayerStream::select(std::optional<LayerRef> shape) {
    if (selected_ != shape) {
        selected_ = std::move(shape);
        ++revision_;
    }
}

const stagekit::LayerShape* LayerStream::find(const LayerRef& shape) const {
    if (shape.layer >= layers_.size()) {
        return nullptr;
    }
    const auto found = layers_[shape.layer].shapes.find(shape.shape);
    return found != layers_[shape.layer].shapes.end() ? &found->second.about : nullptr;
}

std::optional<LayerHit> LayerStream::pick(const Ray& ray, float farthest) const {
    const float speed = stagekit::length(ray.direction);
    std::optional<LayerHit> best;
    float bestGap = 1;
    for (const Mark& mark : marks_) {
        float along = 0;
        const float gap =
            gapToBar(ray, mark.at, mark.at, along) / (mark.half + along * speed * kReach);
        if (gap < bestGap && along <= farthest) {
            bestGap = gap;
            best = {mark.shape, along};
        }
    }
    for (std::size_t layer = 0; layer < layers_.size(); ++layer) {
        for (const auto& [id, shape] : layers_[layer].shapes) {
            const Vec3 middle = shape.bounds.center();
            if (shape.points.size() == 1) {
                continue;
            }
            const float radius = stagekit::length(shape.bounds.size()) / 2;
            float along = 0;
            const float off = gapToBar(ray, middle, middle, along);
            if (off > radius + along * speed * kReach) {
                continue;
            }
            const std::size_t count = shape.points.size();
            const std::size_t bars = count - 1 + (shape.about.closed && count > 2 ? 1 : 0);
            for (std::size_t at = 0; at < bars; ++at) {
                const Vec3& a = shape.points[at];
                const Vec3& b = shape.points[(at + 1) % count];
                const float half = lineHalf(a, b, eye_);
                const float gap = gapToBar(ray, a, b, along) / (half + along * speed * kReach);
                if (gap < bestGap && along <= farthest) {
                    bestGap = gap;
                    best = {{layer, id}, along};
                }
            }
        }
    }
    return best;
}

void LayerStream::drawShape(const Shape& shape, const std::array<float, 4>& tint, float grow,
                            std::vector<Instance>& out) const {
    const std::size_t count = shape.points.size();
    if (count == 1) {
        const Vec3& at = shape.points.front();
        addPoint(at, shape.about.heading, pointHalf(at, eye_) * grow, tint, out);
        return;
    }
    const auto addBar = [&](const Vec3& a, const Vec3& b) {
        out.push_back(barBetween(a, b, lineHalf(a, b, eye_) * grow, tint));
    };
    for (std::size_t at = 0; at + 1 < count; ++at) {
        addBar(shape.points[at], shape.points[at + 1]);
    }
    if (shape.about.closed && count > 2) {
        addBar(shape.points.back(), shape.points.front());
    }
}

void LayerStream::draw() {
    drawn_.clear();
    drawnFrom_ = eye_;
    std::vector<std::pair<float, std::pair<const Shape*, std::size_t>>> order;
    for (std::size_t layer = 0; layer < layers_.size(); ++layer) {
        for (const Shape& shape : std::views::values(layers_[layer].shapes)) {
            if (shape.points.size() > 1) {
                order.push_back({across(shape.bounds.center(), eye_), {&shape, layer}});
            }
        }
    }
    std::ranges::sort(order, {}, [](const auto& entry) { return entry.first; });
    for (const auto& [distance, entry] : order) {
        const auto& [shape, layer] = entry;
        if (drawn_.size() + shape->points.size() > kMostDrawn) {
            break;
        }
        const auto& [red, green, blue] = info(layer).color;
        drawShape(*shape, {red, green, blue, kSolidMode}, 1, drawn_);
    }
}

void LayerStream::drawPoints() {
    points_.clear();
    marks_.clear();
    pointsFrom_ = eye_;
    std::set<std::tuple<std::size_t, int, int, int, int>> taken;
    for (std::size_t layer = 0; layer < layers_.size(); ++layer) {
        for (const auto& [id, shape] : layers_[layer].shapes) {
            if (shape.points.size() != 1) {
                continue;
            }
            const Vec3& at = shape.points.front();
            const float apart = std::fmax(stagekit::length(at - eye_) * kApartShare, kLeastApart);
            const int step = static_cast<int>(std::ceil(std::log2(apart)));
            const auto cell = [&](float value) {
                return static_cast<int>(std::floor(std::ldexp(value, -step)));
            };
            if (points_.size() < kMostDrawn &&
                taken.emplace(layer, step, cell(at.x), cell(at.y), cell(at.z)).second) {
                marks_.push_back({{layer, id}, at, pointHalf(at, eye_)});
                const auto& [red, green, blue] = info(layer).color;
                addPoint(at, shape.about.heading, marks_.back().half,
                         {red, green, blue, kSolidMode}, points_);
            }
        }
    }
}

const std::vector<Instance>& LayerStream::instances() {
    refresh();
    return drawn_;
}

const std::vector<Instance>& LayerStream::points() {
    refresh();
    return points_;
}

void LayerStream::refresh() {
    if (stale_ || !drawnFrom_ || stagekit::length(*drawnFrom_ - eye_) > kRedraw) {
        draw();
    }
    if (stale_ || !pointsFrom_ || stagekit::length(*pointsFrom_ - eye_) > kPointRedraw) {
        drawPoints();
    }
    stale_ = false;
}

std::vector<Instance> LayerStream::outline() const {
    std::vector<Instance> out;
    if (selected_ && selected_->layer < layers_.size()) {
        const auto& shapes = layers_[selected_->layer].shapes;
        if (const auto shape = shapes.find(selected_->shape); shape != shapes.end()) {
            const bool isPoint = shape->second.points.size() == 1;
            drawShape(shape->second, kChosen, isPoint ? kChosenPoint : kChosenLine, out);
        }
    }
    return out;
}

}  // namespace stageforge
