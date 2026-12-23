#include "utility/replace_file.hpp"

#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

template <typename Write>
void replace(const std::filesystem::path& file, const Write& write) {
    std::filesystem::create_directories(file.parent_path());
    std::filesystem::path draft = file;
    draft += ".new";
    write(draft);
    std::filesystem::rename(draft, file);
}

}  // namespace

void replaceFile(const std::filesystem::path& file, stagekit::ByteView data) {
    replace(file, [&](const std::filesystem::path& draft) { stagekit::writeFile(draft, data); });
}

void replaceText(const std::filesystem::path& file, std::string_view text) {
    replace(file, [&](const std::filesystem::path& draft) { stagekit::writeText(draft, text); });
}

}  // namespace stageforge
