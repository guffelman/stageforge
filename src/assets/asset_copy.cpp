#include "assets/asset_copy.hpp"

#include <format>

#include "stagekit/import/blender.hpp"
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

std::string shareModel(const fs::path& file, const fs::path& folder) {
    const stagekit::Bytes data = stagekit::readFile(file);
    const std::string title = file.stem().string();
    const auto taken = [&](const std::string& name) {
        const fs::path target = folder / "models" / name / file.filename();
        return fs::exists(target.parent_path()) &&
               !(fs::exists(target) && stagekit::readFile(target) == data);
    };
    std::string name = title;
    for (int number = 2; taken(name); ++number) {
        name = std::format("{}_{}", title, number);
    }
    return copyIn(folder, std::format("models/{}/{}", name, title), file);
}

std::string bringModel(const fs::path& file, const fs::path& folder) {
    if (stagekit::lowerExtension(file) != ".blend") {
        return shareModel(file, folder);
    }
    const stagekit::TemporaryFolder temporary;
    const fs::path packed = temporary.path() / file.filename();
    stagekit::packBlend(file, packed);
    return shareModel(packed, folder);
}

}  // namespace stageforge
