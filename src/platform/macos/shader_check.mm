#include "platform/shader_check.hpp"

#import <Metal/Metal.h>

#include <format>
#include <regex>

#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

std::string firstError(const std::string& message) {
    static const std::regex kError(R"(program_source:(\d+):\d+: error: ([^\n]*))");
    std::smatch found;
    return std::regex_search(message, found, kError)
               ? std::format("line {}: {}", found.str(1), found.str(2))
               : "The graphics card does not accept this shader";
}

}  // namespace

std::string shaderProblem(const stagekit::ShaderCode& shader) {
    @autoreleasepool {
        static const id<MTLDevice> device = MTLCreateSystemDefaultDevice();
        if (device == nil) {
            stagekit::fail("this Mac has no graphics card that can check a shader");
        }
        NSError* error = nil;
        const id<MTLLibrary> library = [device newLibraryWithSource:@(shader.metal.c_str())
                                                            options:nil
                                                              error:&error];
        if (library == nil) {
            return firstError(error.localizedDescription.UTF8String);
        }
        const bool found = [library newFunctionWithName:@"main0"] != nil;
        return found ? std::string() : firstError({});
    }
}

}  // namespace stageforge
