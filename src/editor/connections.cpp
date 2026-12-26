#include "editor/connections.hpp"

namespace stageforge {

const std::vector<SwitchLink>& Connections::links() {
    if (revision_ != document_.revision()) {
        revision_ = document_.revision();
        links_ = SwitchBoard(document_.scene()).links();
    }
    return links_;
}

}  // namespace stageforge
