#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "courage/level/creature_check.hpp"
#include "editor/move_table.hpp"
#include "editor/scene_view.hpp"

namespace stageforge {

class MovePreview {
public:
    MovePreview(const MoveTable& table, SceneView& view) : table_(table), view_(view) {}

    void choose(const std::string& move);
    void play(bool on) { isPlaying_ = on; }
    void seek(float share);
    void stop();
    bool update(float seconds);

    [[nodiscard]] const std::string& move() const { return move_; }
    [[nodiscard]] const std::vector<level::BladeFrame>& blades() const { return blades_; }
    [[nodiscard]] unsigned revision() const { return revision_; }
    [[nodiscard]] bool isPlaying() const { return isPlaying_; }
    [[nodiscard]] std::size_t frame() const { return static_cast<std::size_t>(frame_); }

private:
    struct Shown {
        ObjectId id = 0;
        std::size_t frame = 0;
        unsigned table = 0;
        stagekit::Placement place;
    };

    void follow();
    void pose(const Object& object, const stagekit::Placement& place);
    void drawTrail(const Object& object, const stagekit::Placement& place);
    [[nodiscard]] const std::vector<float>* motion() const;

    const MoveTable& table_;
    SceneView& view_;
    std::string move_;
    std::vector<level::BladeFrame> blades_;
    std::optional<Shown> shown_;
    unsigned followed_ = 0;
    unsigned revision_ = 0;
    float frame_ = 0;
    bool isPlaying_ = false;
};

}  // namespace stageforge
