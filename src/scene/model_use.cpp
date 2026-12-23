#include "scene/model_use.hpp"

#include <algorithm>

#include "stagekit/utility/error.hpp"

namespace stageforge {

ModelUse readUse(std::string_view name) {
    const auto found = std::ranges::find(kModelUses, name);
    if (found == kModelUses.end()) {
        stagekit::fail("a model cannot be used as {}", name);
    }
    return static_cast<ModelUse>(found - kModelUses.begin());
}

}  // namespace stageforge
