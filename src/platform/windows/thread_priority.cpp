#include "platform/thread_priority.hpp"

#include <windows.h>

namespace stageforge {

void runInBackground() { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); }

}  // namespace stageforge
