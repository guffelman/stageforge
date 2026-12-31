#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>

#include "world/errands.hpp"
#include "world/layer_stream.hpp"

namespace stageforge {

class LinkFinder {
public:
    struct Linked {
        std::size_t layer = 0;
        stagekit::LayerShape shape;
    };

    explicit LinkFinder(IErrands& errands) : errands_(errands) {}

    void open(std::shared_ptr<const OpenPlace> place);
    void close() { open(nullptr); }
    void follow(const LayerStream& layers);

    [[nodiscard]] const Linked* find(const std::string& id) const;
    [[nodiscard]] bool isSearching() const { return isSearching_; }
    [[nodiscard]] float reach() const { return reach_; }
    [[nodiscard]] const std::string& problem() const { return problem_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    struct Search {
        std::map<std::string, Linked> found;
        std::string problem;
    };

    void search(const stagekit::LayerShape& shape);
    void read(const stagekit::Bounds& around, std::set<std::string> links, float reach);
    [[nodiscard]] static Search searched(const stagekit::IWorlds& worlds, const WorldInfo& world,
                                         const stagekit::Bounds& box,
                                         const std::set<std::string>& links);

    IErrands& errands_;
    std::shared_ptr<const OpenPlace> place_;
    std::optional<LayerRef> followed_;
    std::map<std::string, Linked> found_;
    std::string problem_;
    bool isSearching_ = false;
    float reach_ = 0;
    unsigned search_ = 0;
    unsigned revision_ = 0;
};

}  // namespace stageforge
