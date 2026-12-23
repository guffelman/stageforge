#pragma once

#include "play/framework.hpp"

namespace stageforge {

class CourageReborn final : public IFramework {
public:
    [[nodiscard]] std::string id() const override { return "courage-reborn"; }
    [[nodiscard]] std::string title() const override { return "Courage Reborn"; }
    [[nodiscard]] ScriptTemplates templates() const override;
    void writeMod(const Mod& mod, const std::filesystem::path& folder) const override;

    [[nodiscard]] std::vector<std::filesystem::path> defaultPaths() const override;
    [[nodiscard]] std::filesystem::path findProgram(
        const std::filesystem::path& chosen) const override;
    [[nodiscard]] stagekit::Command prepare(const Launch& launch) const override;
    [[nodiscard]] std::optional<Report> parseLog(std::string_view line) const override;
};

}  // namespace stageforge
