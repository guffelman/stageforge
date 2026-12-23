#pragma once

#include <optional>

#include "assets/actor_models.hpp"
#include "scene/scene.hpp"

namespace stageforge {

class Selection {
public:
    Selection(const Scene& scene, const ActorModels& actorModels)
        : scene_(scene), actorModels_(actorModels) {}

    void set(std::optional<ObjectId> id) { id_ = id; }
    void clear() { id_.reset(); }

    [[nodiscard]] std::optional<ObjectId> id() const { return id_; }
    [[nodiscard]] const Object* object() const { return id_ ? scene_.find(*id_) : nullptr; }
    [[nodiscard]] const ActorModel* model() const;

private:
    const Scene& scene_;
    const ActorModels& actorModels_;
    std::optional<ObjectId> id_;
};

}  // namespace stageforge
