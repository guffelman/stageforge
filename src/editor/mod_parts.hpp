#pragma once

#include "project/project_part.hpp"

namespace stageforge {

[[nodiscard]] const ProjectPart& menuPart();
[[nodiscard]] const ProjectPart& itemsPart();
[[nodiscard]] const ProjectPart& missionsPart();
[[nodiscard]] const ProjectPart& effectsPart();

}  // namespace stageforge
