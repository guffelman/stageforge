#include "editor/shapes.hpp"

#include <algorithm>

#include "stagekit/utility/error.hpp"

namespace stageforge {

const Shape& findShape(std::string_view name) {
    const auto found = std::ranges::find(kShapes, name, &Shape::name);
    if (found == kShapes.end()) {
        stagekit::fail("there is no shape called {}", name);
    }
    return *found;
}

}  // namespace stageforge
