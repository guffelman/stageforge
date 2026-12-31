#include "platform/thread_priority.hpp"

#include <pthread/qos.h>

namespace stageforge {

void runInBackground() { pthread_set_qos_class_self_np(QOS_CLASS_UTILITY, 0); }

}  // namespace stageforge
