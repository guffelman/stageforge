#include "frameworks/courage_reborn/courage_reborn.hpp"

namespace stageforge {

Frameworks builtInFrameworks() {
    Frameworks out;
    out.push_back(std::make_unique<CourageReborn>());
    return out;
}

}  // namespace stageforge
