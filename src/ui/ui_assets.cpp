#include "ui/ui_assets.hpp"

#include <utility>

#include "stagekit/utility/files.hpp"
#include "utility/safe_path.hpp"

namespace stageforge {

UiAssets::UiAssets(std::filesystem::path interface, std::filesystem::path pictures)
    : interface_(std::move(interface)), pictures_(std::move(pictures)) {}

std::filesystem::path UiAssets::pathOf(const std::string& name) const {
    if (name.starts_with(kPictureFolder)) {
        return safePath(pictures_, name.substr(kPictureFolder.size()));
    }
    return safePath(interface_, name);
}

bool UiAssets::exists(const std::string& name) const {
    return !name.empty() && std::filesystem::is_regular_file(pathOf(name));
}

bool UiAssets::read(const std::string& name, std::vector<uint8_t>& out) const {
    if (!exists(name)) {
        return false;
    }
    out = stagekit::readFile(pathOf(name));
    return true;
}

}  // namespace stageforge
