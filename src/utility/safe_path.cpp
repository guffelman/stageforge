#include "utility/safe_path.hpp"

#include <algorithm>

#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

bool isSlash(char letter) { return letter == '/' || letter == '\\'; }

}  // namespace

std::filesystem::path safePath(const std::filesystem::path& folder,
                               const std::filesystem::path& name) {
    const bool cutShort = std::ranges::find(name.native(), '\0') != name.native().end();
    if (name.empty() || cutShort || name.has_root_path() ||
        std::ranges::find(name, "..") != name.end()) {
        stagekit::fail("\"{}\" is not a file inside {}", name.string(), folder.string());
    }
    return folder / name;
}

std::string localPath(std::string path) {
    // Windows reads both \\host and \??\UNC\host as a network share.
    if (path.size() > 1 && isSlash(path[0]) && (isSlash(path[1]) || path[1] == '?')) {
        stagekit::fail("{} is on a network share, copy it to this computer first", path);
    }
    return path;
}

std::string plainName(std::string_view title, std::string_view fallback) {
    std::string out;
    for (const char c : title) {
        const bool digit = c >= '0' && c <= '9';
        const char lower = c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c;
        if ((lower >= 'a' && lower <= 'z') || (digit && !out.empty())) {
            out += lower;
        } else if (!out.empty() && out.back() != '_') {
            out += '_';
        }
    }
    return out.empty() ? std::string(fallback) : out;
}

}  // namespace stageforge
