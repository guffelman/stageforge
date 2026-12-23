#include "utility/replace_file.hpp"

#include "stagekit/utility/files.hpp"

namespace stageforge {

void replaceText(const std::filesystem::path& file, std::string_view text) {
    std::filesystem::create_directories(file.parent_path());
    std::filesystem::path draft = file;
    draft += ".new";
    stagekit::writeText(draft, text);
    std::filesystem::rename(draft, file);
}

}  // namespace stageforge
