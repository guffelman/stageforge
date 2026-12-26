#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "stagekit/framework/framework.hpp"

namespace stageforge {

struct NamedMod {
    std::string name;
    std::filesystem::path folder;
};

struct ModClash {
    std::string first;
    std::string second;
    std::vector<std::string> shared;
};

[[nodiscard]] std::vector<ModClash> findClashes(const stagekit::IFramework& framework,
                                                const std::vector<NamedMod>& mods);

}  // namespace stageforge
