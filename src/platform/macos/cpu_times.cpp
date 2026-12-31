#include "platform/cpu_times.hpp"

#include <mach/mach.h>
#include <sys/resource.h>
#include <unistd.h>

namespace stageforge {
namespace {

double secondsOf(const timeval& time) {
    return static_cast<double>(time.tv_sec) + static_cast<double>(time.tv_usec) / 1e6;
}

}  // namespace

std::optional<CpuTimes> cpuTimes() {
    host_cpu_load_info_data_t load{};
    mach_msg_type_number_t count = HOST_CPU_LOAD_INFO_COUNT;
    const mach_port_t host = mach_host_self();
    const kern_return_t result =
        host_statistics(host, HOST_CPU_LOAD_INFO, reinterpret_cast<host_info_t>(&load), &count);
    mach_port_deallocate(mach_task_self(), host);
    rusage own{};
    if (result != KERN_SUCCESS || getrusage(RUSAGE_SELF, &own) != 0) {
        return std::nullopt;
    }
    const auto perSecond = static_cast<double>(sysconf(_SC_CLK_TCK));
    const auto spent = [&](int state) {
        return static_cast<double>(load.cpu_ticks[state]) / perSecond;
    };
    const double busy = spent(CPU_STATE_USER) + spent(CPU_STATE_SYSTEM) + spent(CPU_STATE_NICE);
    return CpuTimes{busy, busy + spent(CPU_STATE_IDLE),
                    secondsOf(own.ru_utime) + secondsOf(own.ru_stime)};
}

}  // namespace stageforge
