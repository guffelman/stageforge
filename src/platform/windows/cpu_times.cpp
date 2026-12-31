#include "platform/cpu_times.hpp"

#include <windows.h>

namespace stageforge {
namespace {

double secondsOf(const FILETIME& time) {
    const ULARGE_INTEGER ticks{{time.dwLowDateTime, time.dwHighDateTime}};
    return static_cast<double>(ticks.QuadPart) / 1e7;
}

}  // namespace

std::optional<CpuTimes> cpuTimes() {
    FILETIME idle{};
    FILETIME kernel{};
    FILETIME user{};
    FILETIME started{};
    FILETIME ended{};
    FILETIME ownKernel{};
    FILETIME ownUser{};
    if (GetSystemTimes(&idle, &kernel, &user) == 0 ||
        GetProcessTimes(GetCurrentProcess(), &started, &ended, &ownKernel, &ownUser) == 0) {
        return std::nullopt;
    }
    const double all = secondsOf(kernel) + secondsOf(user);
    return CpuTimes{all - secondsOf(idle), all, secondsOf(ownKernel) + secondsOf(ownUser)};
}

}  // namespace stageforge
