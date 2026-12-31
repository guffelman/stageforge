#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "scene/camera.hpp"
#include "scene/instance.hpp"
#include "scene/place.hpp"
#include "world/errands.hpp"
#include "world/world_info.hpp"

namespace stageforge {

struct LayerRef {
    std::size_t layer = 0;
    std::string shape;
    bool operator==(const LayerRef&) const = default;
};

struct LayerHit {
    LayerRef shape;
    float distance = 0;
};

class LayerStream {
public:
    static constexpr std::size_t kMostDrawn = 24000;
    static constexpr float kUsualSight = 300;

    struct Near {
        const stagekit::LayerShape* shape = nullptr;
        float distance = 0;
    };

    explicit LayerStream(IErrands& errands) : errands_(errands) {}

    void open(std::shared_ptr<const OpenPlace> place);
    void close();
    void turn(std::size_t layer, bool on);
    void look(const stagekit::Vec3& eye);
    void select(std::optional<LayerRef> shape);

    [[nodiscard]] bool isOn(std::size_t layer) const { return layers_.at(layer).on; }
    [[nodiscard]] std::size_t count(std::size_t layer) const;
    [[nodiscard]] bool reading(std::size_t layer) const { return layers_.at(layer).running > 0; }
    [[nodiscard]] const std::string& problem(std::size_t layer) const {
        return layers_.at(layer).problem;
    }
    [[nodiscard]] std::vector<Near> near(std::size_t layer) const;
    [[nodiscard]] const std::optional<LayerRef>& selected() const { return selected_; }
    [[nodiscard]] const stagekit::LayerShape* find(const LayerRef& shape) const;
    [[nodiscard]] const stagekit::LayerInfo& info(std::size_t layer) const {
        return place_->world->layers.at(layer);
    }
    [[nodiscard]] std::size_t size() const { return layers_.size(); }
    [[nodiscard]] bool anyShown() const {
        return std::ranges::any_of(layers_, [](const Layer& each) { return each.on; });
    }
    [[nodiscard]] std::optional<LayerHit> pick(const Ray& ray, float farthest) const;
    [[nodiscard]] const std::vector<Instance>& instances();
    [[nodiscard]] const std::vector<Instance>& points();
    [[nodiscard]] std::vector<Instance> outline() const;
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    using CellId = std::array<int, 2>;
    struct Shape {
        stagekit::LayerShape about;
        std::vector<stagekit::Vec3> points;
        stagekit::Bounds bounds;
        std::size_t holders = 0;
    };
    struct Cell {
        std::vector<std::string> shapes;
        bool ready = false;
    };
    struct Layer {
        bool on = false;
        float sight = 0;
        float side = 0;
        std::map<CellId, Cell> cells;
        std::map<std::string, Shape, std::less<>> shapes;
        std::size_t running = 0;
        std::string problem;
    };
    struct Mark {
        LayerRef shape;
        stagekit::Vec3 at;
        float half = 0;
    };
    struct Read {
        std::vector<stagekit::LayerShape> shapes;
        std::string problem;
    };

    void choose(std::size_t layer);
    void read(std::size_t layer, const CellId& cell);
    void receive(std::size_t layer, const CellId& cell, Read read);
    void drop(Layer& layer, const Cell& cell);
    void draw();
    void drawPoints();
    void refresh();
    void drawShape(const Shape& shape, const std::array<float, 4>& tint, float grow,
                   std::vector<Instance>& out) const;

    IErrands& errands_;
    std::shared_ptr<const OpenPlace> place_;
    std::vector<Layer> layers_;
    std::optional<LayerRef> selected_;
    stagekit::Vec3 eye_;
    std::optional<stagekit::Vec3> drawnFrom_;
    std::vector<Instance> drawn_;
    std::optional<stagekit::Vec3> pointsFrom_;
    std::vector<Instance> points_;
    std::vector<Mark> marks_;
    bool stale_ = true;
    unsigned revision_ = 0;
};

}  // namespace stageforge
