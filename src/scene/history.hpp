#pragma once

#include <vector>

#include "scene/scene.hpp"

namespace stageforge {

class History {
public:
    bool apply(Scene& scene, Change change);
    bool undo(Scene& scene);
    bool redo(Scene& scene);
    void leaveGame();
    void markSaved() { saved_ = done_; }

    [[nodiscard]] bool canUndo() const { return done_ > 0; }
    [[nodiscard]] bool canRedo() const { return done_ < changes_.size(); }
    [[nodiscard]] bool unsaved() const { return saved_ != done_; }

private:
    std::vector<Change> changes_;
    std::size_t done_ = 0;
    std::optional<std::size_t> saved_ = 0;
};

}  // namespace stageforge
