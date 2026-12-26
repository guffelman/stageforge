#include "project/prefab_files.hpp"

#include <algorithm>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kPrefabs = "prefabs";

}  // namespace

fs::path prefabFolder(const fs::path& root, const std::string& name) {
    if (name.empty()) {
        stagekit::fail("a prefab needs a name");
    }
    return stagekit::safePath(root / kPrefabs, name);
}

std::vector<std::string> prefabsIn(const fs::path& root) {
    std::vector<std::string> out;
    if (!fs::is_directory(root / kPrefabs)) {
        return out;
    }
    for (const auto& entry : fs::directory_iterator(root / kPrefabs)) {
        if (fs::exists(entry.path() / kPrefabFile)) {
            out.push_back(entry.path().filename().string());
        }
    }
    std::ranges::sort(out);
    return out;
}

}  // namespace stageforge
