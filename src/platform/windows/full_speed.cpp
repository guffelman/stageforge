#include "platform/full_speed.hpp"

#include <windows.h>

namespace stageforge {

bool setFullSpeed(bool on) {
    PROCESS_POWER_THROTTLING_STATE state{};
    state.Version = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    state.ControlMask = on ? PROCESS_POWER_THROTTLING_EXECUTION_SPEED : 0;
    return SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &state,
                                 sizeof(state)) != FALSE;
}

}  // namespace stageforge
