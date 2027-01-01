#include "project/file_states.hpp"

#include "stagekit/utility/files.hpp"
#include "utility/hash.hpp"

namespace stageforge {

FileState stateOf(const std::filesystem::path& file) {
    if (!std::filesystem::exists(file)) {
        return std::nullopt;
    }
    return Hash().add(stagekit::readText(file)).value();
}

}  // namespace stageforge
