#pragma once

#include <optional>
#include <set>
#include <string>
#include <vector>

#include "assets/actor_models.hpp"
#include "scene/scene.hpp"

namespace stageforge {

class Selection {
public:
    Selection(const Scene& scene, const ActorModels& actorModels)
        : scene_(scene), actorModels_(actorModels) {}

    void set(std::optional<ObjectId> id);
    void set(const std::vector<ObjectId>& ids);
    void add(const std::vector<ObjectId>& ids);
    void toggle(ObjectId id);
    void clear() { set(std::nullopt); }

    [[nodiscard]] const std::set<ObjectId>& ids() const { return ids_; }
    [[nodiscard]] std::optional<ObjectId> id() const { return last_; }
    // The last one selected, or any other when undo took that one away.
    [[nodiscard]] const Object* object() const;
    // All of them, starting with object().
    [[nodiscard]] std::vector<const Object*> objects() const;
    [[nodiscard]] const Object* only() const;
    [[nodiscard]] const ActorModel* model() const;
    [[nodiscard]] std::string modelKey() const;

private:
    const Scene& scene_;
    const ActorModels& actorModels_;
    std::set<ObjectId> ids_;
    std::optional<ObjectId> last_;
};

}  // namespace stageforge
