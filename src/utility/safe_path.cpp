#include "utility/safe_path.hpp"

#include <algorithm>
#include <cctype>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

bool isSlash(char letter) { return letter == '/' || letter == '\\'; }

}  // namespace

std::string localPath(std::string path) {
    // Windows reads both \\host and \??\UNC\host as a network share.
    if (path.size() > 1 && isSlash(path[0]) && (isSlash(path[1]) || path[1] == '?')) {
        stagekit::fail("{} is on a network share, copy it to this computer first", path);
    }
    return path;
}

std::string projectPath(std::string path) {
    (void)stagekit::safePath("the project", localPath(path));
    return path;
}

std::string lowerExtension(const std::filesystem::path& file) {
    std::string out = file.extension().string();
    std::ranges::transform(out, out.begin(), [](unsigned char c) { return std::tolower(c); });
    return out;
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
