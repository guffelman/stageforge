#include "world/world_limits.hpp"

#include <algorithm>
#include <cstdint>
#include <system_error>

namespace stageforge {
namespace {

constexpr std::size_t kMega = std::size_t{1} << 20U;
constexpr std::size_t kGiga = std::size_t{1} << 30U;
constexpr std::size_t kRegionShare = 48;
constexpr std::size_t kMapShare = 96;
constexpr std::size_t kGraphicsShare = 3;
constexpr std::size_t kPlantShare = 96;
constexpr std::size_t kDiskShare = 20;

}  // namespace

WorldLimits limitsFor(const ComputerMemory& memory, unsigned modelShare,
                      const std::filesystem::path& cache) {
    std::error_code problem;
    const std::filesystem::space_info disk = std::filesystem::space(cache, problem);
    const std::uintmax_t left = problem ? 0 : disk.available;
    const std::size_t graphics =
        memory.graphics > 0 ? memory.graphics / kGraphicsShare : memory.all;
    return {
        .regions = std::clamp(memory.all / kRegionShare, 256 * kMega, 2 * kGiga),
        .models = std::clamp(std::min(memory.all / modelShare, graphics), 512 * kMega, 8 * kGiga),
        .plants = std::clamp(memory.all / kPlantShare, 128 * kMega, 512 * kMega),
        .map = std::clamp(memory.all / kMapShare, 128 * kMega, 256 * kMega),
        .disk = static_cast<std::size_t>(
            std::clamp<std::uintmax_t>(left / kDiskShare, 64 * kMega, 8 * kGiga))};
}

}  // namespace stageforge
