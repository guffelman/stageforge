#include "ui/ui_assets.hpp"

#include <utility>

#include "stagekit/utility/files.hpp"

namespace stageforge {

UiAssets::UiAssets(std::filesystem::path interface, Folders pictures)
    : interface_(std::move(interface)), pictures_(std::move(pictures)) {}

std::filesystem::path UiAssets::pathOf(const std::string& name) const {
    const std::size_t slash = name.find('/');
    if (const auto found = pictures_.find(name.substr(0, slash));
        slash != std::string::npos && found != pictures_.end()) {
        return stagekit::safePath(found->second, name.substr(slash + 1));
    }
    return stagekit::safePath(interface_, name);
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
