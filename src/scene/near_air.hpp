#pragma once

#include <cstdint>
#include <vector>

#include "scene/air_tables.hpp"
#include "scene/day_light.hpp"

namespace stageforge {

[[nodiscard]] std::vector<std::uint32_t> nearAirWords(const AirTables& tables, const DayLight& day,
                                                      float eyeHeight);

}  // namespace stageforge
