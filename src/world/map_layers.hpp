#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "world/errands.hpp"
#include "world/layer_stream.hpp"
#include "world/map_box.hpp"

namespace stageforge {

class MapLayers {
public:
    static constexpr float kWidest = 4000;
    static constexpr std::size_t kMostPoints = 20000;

    struct Shape {
        std::string id;
        std::vector<std::array<float, 2>> points;
        bool closed = false;
    };
    struct Drawn {
        std::size_t layer = 0;
        std::vector<Shape> shapes;
        bool hasMore = false;
    };

    MapLayers(IErrands& errands, const LayerStream& layers) : errands_(errands), layers_(layers) {}

    void close();
    void look(const MapBox& box);
    void hide();
    void update();

    [[nodiscard]] const std::vector<Drawn>& drawn() const { return drawn_; }
    [[nodiscard]] bool isTooWide() const { return shown_ && box_.side() > kWidest; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    void read(std::vector<std::size_t> layers);

    IErrands& errands_;
    const LayerStream& layers_;
    MapBox box_;
    bool shown_ = false;
    bool running_ = false;
    MapBox readBox_;
    std::vector<std::size_t> readLayers_;
    std::vector<Drawn> drawn_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
