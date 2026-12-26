#include "editor/asset_copy.hpp"

#include "stagekit/import/gltf_file.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/project_paths.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

void replaceFile(const fs::path& from, const fs::path& to) {
    fs::create_directories(to.parent_path());
    fs::copy_file(from, to, fs::copy_options::overwrite_existing);
}

}  // namespace

std::string copyIn(const fs::path& root, const std::string& name, const fs::path& from) {
    const std::string source = name + stagekit::lowerExtension(from);
    const fs::path target = root / source;
    if (fs::exists(target) && fs::equivalent(from, target)) {
        return source;
    }
    for (const fs::path& part : stagekit::importer::modelParts(from)) {
        replaceFile(from.parent_path() / part, stagekit::safePath(target.parent_path(), part));
    }
    replaceFile(from, target);
    return source;
}

}  // namespace stageforge
