#pragma once

#include <optional>
#include <vector>

#include "editor/document.hpp"
#include "scene/switches.hpp"

namespace stageforge {

class Connections {
public:
    explicit Connections(const Document& document) : document_(document) {}

    [[nodiscard]] const std::vector<SwitchLink>& links();

private:
    const Document& document_;
    std::optional<unsigned> revision_;
    std::vector<SwitchLink> links_;
};

}  // namespace stageforge
