#include "ui/topics/topics.hpp"

#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "ui/topics/world_json.hpp"
#include "world/world_info.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr std::size_t kMostLinks = 200;

json layersMessage(const LayerStream& layers) {
    json out = json::array();
    for (std::size_t layer = 0; layer < layers.size(); ++layer) {
        const stagekit::LayerInfo& info = layers.info(layer);
        out.push_back({{"layer", layer},
                       {"title", info.title},
                       {"icon", info.icon},
                       {"color", info.color},
                       {"on", layers.isOn(layer)},
                       {"count", layers.isOn(layer) ? layers.count(layer) : 0},
                       {"reading", layers.reading(layer)},
                       {"problem", layers.problem(layer)}});
    }
    return {{"type", "layers"}, {"layers", std::move(out)}};
}

float lengthOf(const stagekit::LayerShape& shape) {
    float out = 0;
    for (std::size_t at = 1; at < shape.points.size(); ++at) {
        out += stagekit::length(shape.points[at] - shape.points[at - 1]);
    }
    if (shape.closed && shape.points.size() > 2) {
        out += stagekit::length(shape.points.front() - shape.points.back());
    }
    return out;
}

json linkMessage(const std::string& id, std::size_t own, const LayerStream& layers,
                 const LinkFinder& finder) {
    const stagekit::LayerShape* shape = layers.find({own, id});
    std::size_t layer = own;
    if (const LinkFinder::Linked* linked = finder.find(id); shape == nullptr && linked != nullptr) {
        shape = &linked->shape;
        layer = linked->layer;
    }
    return {{"id", id},
            {"layer", layer},
            {"layerTitle", layers.info(layer).title},
            {"title", shape != nullptr ? json(shape->title) : json(nullptr)}};
}

json shapeMessage(Editor& editor) {
    const LayerStream& layers = editor.desk().layers();
    const LinkFinder& finder = editor.desk().links();
    json out{{"type", "shape"}, {"shape", nullptr}};
    const auto& chosen = layers.selected();
    const stagekit::LayerShape* shape = chosen ? layers.find(*chosen) : nullptr;
    if (shape == nullptr) {
        return out;
    }
    const stagekit::LayerInfo& info = layers.info(chosen->layer);
    json links = json::array();
    for (std::size_t at = 0; at < std::min(shape->links.size(), kMostLinks); ++at) {
        links.push_back(linkMessage(shape->links[at], chosen->layer, layers, finder));
    }
    out["shape"] = {{"layer", chosen->layer},
                    {"layerTitle", info.title},
                    {"icon", info.icon},
                    {"color", info.color},
                    {"id", shape->id},
                    {"title", shape->title},
                    {"place", editor.world().place().axes.text(shape->points.front())},
                    {"points", shape->points.size()},
                    {"length", lengthOf(*shape)},
                    {"width", shape->width},
                    {"closed", shape->closed},
                    {"facts", shape->facts},
                    {"links", std::move(links)},
                    {"searching", finder.isSearching()},
                    {"reach", finder.reach()},
                    {"linkProblem", finder.problem()},
                    {"linkCount", shape->links.size()}};
    return out;
}

LayerRef readShape(const json& in) {
    return {in.at("layer").get<std::size_t>(), in.at("id").get<std::string>()};
}

void offerShapes(Pages& pages, Editor& editor) {
    struct Row {
        LayerRef shape;
        std::string title;
        float distance = 0;
    };
    auto found = std::make_shared<std::vector<Row>>();
    pages.offer("shapes",
                {.revision = [&] { return editor.desk().layers().revision(); },
                 .search =
                     [&editor, found](const json& query) {
                         const auto layer = query.at("layer").get<std::size_t>();
                         const LayerStream& layers = editor.desk().layers();
                         found->clear();
                         if (layer < layers.size()) {
                             for (const LayerStream::Near& near : layers.near(layer)) {
                                 found->push_back(
                                     {{layer, near.shape->id}, near.shape->title, near.distance});
                             }
                         }
                         return found->size();
                     },
                 .row =
                     [found](std::size_t row) {
                         const auto& [shape, title, distance] = (*found)[row];
                         return json{{"layer", shape.layer},
                                     {"id", shape.shape},
                                     {"title", title.empty() ? shape.shape : title},
                                     {"distance", std::round(distance)}};
                     }});
}

}  // namespace

void addLayers(const UiPorts& ui, Editor& editor) {
    ui.commands.add("turnLayer", [&](const json& in) {
        if (editor.world().isOpen()) {
            editor.desk().layers().turn(in.at("layer").get<std::size_t>(), in.at("on").get<bool>());
        }
    });
    ui.commands.add("selectShape", [&](const json& in) {
        editor.selection().clear();
        if (in.value("go", false)) {
            editor.desk().goToShape(readShape(in));
        } else {
            editor.desk().layers().select(readShape(in));
        }
    });
    ui.commands.add("dropShape", [&](const json&) { editor.desk().layers().select(std::nullopt); });
    ui.feed.watch([&] { return layersMessage(editor.desk().layers()); });
    ui.feed.watch(
        [&] { return editor.desk().layers().revision() + editor.desk().links().revision(); },
        [&] { return shapeMessage(editor); });
    offerShapes(ui.pages, editor);
}

}  // namespace stageforge
