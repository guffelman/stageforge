#pragma once

#include <array>
#include <cstddef>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include "assets/model_name.hpp"
#include "scene/place.hpp"
#include "stagekit/plugin/game_moment.hpp"
#include "stagekit/utility/math.hpp"
#include "world/model_table.hpp"

namespace stageforge {

struct LiveThing {
    ModelName model;
    stagekit::GameThingKind kind = stagekit::GameThingKind::Object;
    std::string object;
    Stand stand;
    stagekit::Matrix place;
    std::array<float, 4> look{};
};

class LiveThings {
public:
    struct Piece {
        std::optional<ModelId> model;
        stagekit::GameThingKind kind = stagekit::GameThingKind::Object;
        std::string object;
        Stand stand;
        stagekit::Matrix place;
        std::array<float, 4> look{};
    };
    struct Changes {
        bool hasNewModels = false;
        bool hidesOthers = false;
    };

    Changes set(const std::vector<LiveThing>& things, ModelTable& models);
    void need(ModelTable& models, const stagekit::Vec3& eye) const;
    void clear();

    [[nodiscard]] bool empty() const { return pieces_.empty(); }
    [[nodiscard]] const std::vector<Piece>& pieces() const { return pieces_; }
    [[nodiscard]] const std::map<std::string, std::size_t, std::less<>>& objects() const {
        return objects_;
    }
    [[nodiscard]] const Piece* find(std::string_view object) const;

private:
    std::vector<Piece> pieces_;
    std::set<ModelId> models_;
    std::map<std::string, std::size_t, std::less<>> objects_;
};

struct LiveBall {
    stagekit::Vec3 middle;
    float radius = 0;
};

[[nodiscard]] stagekit::Bounds boundsOf(const LiveThings::Piece& piece, const ModelTable& models);
[[nodiscard]] bool isBoxed(const LiveThings::Piece& piece, const ModelTable& models);
[[nodiscard]] LiveBall ballOf(const LiveThings::Piece& piece, const ModelTable& models);
[[nodiscard]] std::vector<stagekit::Vec3> namelessNear(const LiveThings& things,
                                                       const ModelTable& models,
                                                       const stagekit::Vec3& eye, float reach);

}  // namespace stageforge
