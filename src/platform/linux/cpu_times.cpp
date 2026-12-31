#include "platform/cpu_times.hpp"

#include <sys/resource.h>
#include <unistd.h>

#include <array>
#include <cstddef>
#include <fstream>
#include <numeric>
#include <string>

namespace stageforge {
namespace {

constexpr std::size_t kIdle = 3;
constexpr std::size_t kWaiting = 4;

double secondsOf(const timeval& time) {
    return static_cast<double>(time.tv_sec) + static_cast<double>(time.tv_usec) / 1e6;
}

}  // namespace

std::optional<CpuTimes> cpuTimes() {
    std::ifstream file("/proc/stat");
    std::string name;
    std::array<double, 8> ticks{};
    file >> name;
    for (double& each : ticks) {
        file >> each;
    }
    rusage own{};
    if (!file || name != "cpu" || getrusage(RUSAGE_SELF, &own) != 0) {
        return std::nullopt;
    }
    const auto perSecond = static_cast<double>(sysconf(_SC_CLK_TCK));
    const double all = std::accumulate(ticks.begin(), ticks.end(), 0.0) / perSecond;
    return CpuTimes{all - (ticks[kIdle] + ticks[kWaiting]) / perSecond, all,
                    secondsOf(own.ru_utime) + secondsOf(own.ru_stime)};
}

}  // namespace stageforge
