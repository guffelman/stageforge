#include "project/plugin_copies.hpp"

#include <cstdint>
#include <map>

#include "project/project_files.hpp"
#include "stagekit/project/scripts.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

using BySize = std::multimap<std::uintmax_t, fs::path>;

BySize assetsIn(const fs::path& folder) {
    BySize out;
    for (const auto& entry : fs::recursive_directory_iterator(folder)) {
        if (entry.is_regular_file() && kindOfFile(entry.path())) {
            out.emplace(entry.file_size(), entry.path());
        }
    }
    return out;
}

bool isSkipped(const fs::path& folder) {
    const std::string name = folder.filename().string();
    return name.starts_with('.') || name == stagekit::kPlugins;
}

}  // namespace

void refreshCopies(const fs::path& project, const fs::path& before, const fs::path& now) {
    const BySize known = assetsIn(before);
    for (auto entry = fs::recursive_directory_iterator(project);
         entry != fs::recursive_directory_iterator(); ++entry) {
        if (entry->is_directory()) {
            if (isSkipped(entry->path())) {
                entry.disable_recursion_pending();
            }
            continue;
        }
        const auto [first, last] = known.equal_range(entry->file_size());
        for (auto old = first; old != last; ++old) {
            const fs::path fresh = now / old->second.lexically_relative(before);
            if (fs::is_regular_file(fresh) &&
                stagekit::readFile(entry->path()) == stagekit::readFile(old->second)) {
                fs::copy_file(fresh, entry->path(), fs::copy_options::overwrite_existing);
                break;
            }
        }
    }
}

}  // namespace stageforge
