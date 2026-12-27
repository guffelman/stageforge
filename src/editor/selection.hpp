#pragma once

#include <functional>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "assets/actor_models.hpp"
#include "scene/level.hpp"

namespace stageforge {

class Selection {
public:
    Selection(const Scene& scene, const ActorModels& actorModels, std::function<void()> onPick)
        : scene_(scene), actorModels_(actorModels), onPick_(std::move(onPick)) {}

    void set(std::optional<ObjectId> id);
    void set(const std::vector<ObjectId>& ids);
    void add(const std::vector<ObjectId>& ids);
    void toggle(ObjectId id) { toggle(std::vector{id}); }
    void toggle(const std::vector<ObjectId>& ids);
    void clear() { set(std::nullopt); }

    [[nodiscard]] const std::set<ObjectId>& ids() const { return ids_; }
    [[nodiscard]] std::optional<ObjectId> id() const { return last_; }
    [[nodiscard]] const Object* object() const;
    [[nodiscard]] std::vector<const Object*> objects() const;
    [[nodiscard]] const Object* only() const;
    [[nodiscard]] const ActorModel* model() const;
    [[nodiscard]] std::string modelKey() const;

private:
    const Scene& scene_;
    const ActorModels& actorModels_;
    std::function<void()> onPick_;
    std::set<ObjectId> ids_;
    std::optional<ObjectId> last_;
};

}  // namespace stageforge
