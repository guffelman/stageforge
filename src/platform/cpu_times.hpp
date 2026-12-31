#pragma once

#include <optional>

namespace stageforge {

struct CpuTimes {
    double busy = 0;
    double all = 0;
    double own = 0;
};

[[nodiscard]] std::optional<CpuTimes> cpuTimes();

}  // namespace stageforge
