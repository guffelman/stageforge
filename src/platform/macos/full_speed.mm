#include "platform/full_speed.hpp"

#import <Foundation/Foundation.h>

namespace stageforge {
namespace {

id<NSObject> s_activity = nil;

}  // namespace

bool setFullSpeed(bool on) {
    NSProcessInfo* process = [NSProcessInfo processInfo];
    if (s_activity != nil) {
        [process endActivity:s_activity];
        s_activity = nil;
    }
    if (on) {
        s_activity =
            [process beginActivityWithOptions:NSActivityUserInitiatedAllowingIdleSystemSleep
                                       reason:@"following the running game"];
    }
    return !on || s_activity != nil;
}

}  // namespace stageforge
