#include "assets/asset_copy.hpp"

#include <format>

#include "stagekit/import/blender.hpp"
#include "stagekit/import/file_kinds.hpp"
#include "stagekit/import/gltf_meshes.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/project_paths.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

void replaceFile(const fs::path& from, const fs::path& to) {
    fs::create_directories(to.parent_path());
    fs::copy_file(from, to, fs::copy_options::overwrite_existing);
}

stagekit::Bytes textureList(const fs::path& model) {
    const fs::path list = stagekit::importer::textureListFile(model);
    return fs::exists(list) ? stagekit::readFile(list) : stagekit::Bytes{};
}

bool isSameModel(const fs::path& from, const fs::path& to) {
    const stagekit::Bytes list = textureList(from);
    return fs::exists(to) && stagekit::readFile(from) == stagekit::readFile(to) &&
           (list.empty() || list == textureList(to));
}

bool isFree(const fs::path& model) {
    return !fs::exists(model) && !fs::exists(stagekit::importer::textureListFile(model));
}

void copyTextureList(const fs::path& from, const fs::path& to) {
    if (const fs::path list = stagekit::importer::textureListFile(from); fs::exists(list)) {
        fs::copy_file(list, stagekit::importer::textureListFile(to),
                      fs::copy_options::skip_existing);
    }
}

}  // namespace

std::string copyIn(const fs::path& root, const std::string& name, const fs::path& from) {
    const std::string kind = stagekit::lowerExtension(from);
    const bool isModel = stagekit::isModelFile(from);
    std::string source = name + kind;
    fs::path target = root / source;
    if (fs::exists(target) && fs::equivalent(from, target)) {
        return source;
    }
    if (isModel && textureList(from) != textureList(target)) {
        for (int number = 2; !isFree(target) && !isSameModel(from, target); ++number) {
            source = std::format("{}_{}{}", name, number, kind);
            target = root / source;
        }
    }
    for (const fs::path& part : stagekit::importer::modelParts(from)) {
        replaceFile(from.parent_path() / part, stagekit::safePath(target.parent_path(), part));
    }
    replaceFile(from, target);
    if (isModel) {
        copyTextureList(from, target);
    }
    return source;
}

std::string shareModel(const fs::path& file, const fs::path& folder) {
    const std::string title = file.stem().string();
    const auto taken = [&](const std::string& name) {
        const fs::path target = folder / "models" / name / file.filename();
        return fs::exists(target.parent_path()) && !isSameModel(file, target);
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
    copyTextureList(file, packed);
    return shareModel(packed, folder);
}

}  // namespace stageforge
