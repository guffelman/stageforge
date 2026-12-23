#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "play/mod.hpp"
#include "stagekit/utility/math.hpp"
#include "stagekit/utility/process.hpp"

namespace stageforge {

struct StartPoint {
    unsigned room = 0;
    unsigned layer = 0;
    stagekit::Vec3 position;
    stagekit::Vec3 facing{0, 0, 1};
    float hour = 12;
};

struct Launch {
    Mod mod;
    std::vector<std::filesystem::path> otherMods;
    StartPoint start;
    std::filesystem::path program;
    std::filesystem::path disc;
    std::filesystem::path home;
};

struct Report {
    enum class Kind { Arrived, Problem };

    Kind kind = Kind::Problem;
    std::string text;
};

struct ScriptTemplates {
    std::string_view actor;
    std::string_view stage;
};

class IFramework {
public:
    virtual ~IFramework() = default;

    [[nodiscard]] virtual std::string id() const = 0;
    [[nodiscard]] virtual std::string title() const = 0;
    [[nodiscard]] virtual ScriptTemplates templates() const = 0;
    virtual void writeMod(const Mod& mod, const std::filesystem::path& folder) const = 0;

    [[nodiscard]] virtual std::vector<std::filesystem::path> defaultPaths() const = 0;
    [[nodiscard]] virtual std::filesystem::path findProgram(
        const std::filesystem::path& chosen) const = 0;
    [[nodiscard]] virtual stagekit::Command prepare(const Launch& launch) const = 0;
    [[nodiscard]] virtual std::optional<Report> parseLog(std::string_view line) const = 0;
};

using Frameworks = std::vector<std::unique_ptr<const IFramework>>;

[[nodiscard]] Frameworks builtInFrameworks();

}  // namespace stageforge
