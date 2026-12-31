#pragma once

#include <cstddef>
#include <filesystem>

namespace stageforge {

struct WorldLimits {
    std::size_t regions = std::size_t{512} << 20U;
    std::size_t models = std::size_t{2} << 30U;
    std::size_t plants = std::size_t{256} << 20U;
    std::size_t map = std::size_t{128} << 20U;
    std::size_t disk = std::size_t{2} << 30U;
};

struct ComputerMemory {
    std::size_t all = 0;
    std::size_t graphics = 0;
};

[[nodiscard]] WorldLimits limitsFor(const ComputerMemory& memory, unsigned modelShare,
                                    const std::filesystem::path& cache);

}  // namespace stageforge
