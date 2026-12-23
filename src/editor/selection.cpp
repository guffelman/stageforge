#include "editor/selection.hpp"

namespace stageforge {

const ActorModel* Selection::model() const {
    const Object* selected = object();
    return selected != nullptr && !selected->isModel() ? actorModels_.find(*selected) : nullptr;
}

}  // namespace stageforge
