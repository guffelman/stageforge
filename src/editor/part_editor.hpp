#pragma once

#include <filesystem>
#include <nlohmann/json.hpp>
#include <string>
#include <utility>

#include "editor/project_part.hpp"

namespace stageforge {

[[nodiscard]] const ProjectPart& menuPart();
[[nodiscard]] const ProjectPart& itemsPart();
[[nodiscard]] const ProjectPart& missionsPart();
[[nodiscard]] const ProjectPart& effectsPart();

class PartEditor {
public:
    explicit PartEditor(const ProjectPart& part) : part_(part), held_(part.empty), saved_(held_) {}

    void setProject(const std::filesystem::path& root, nlohmann::json held);
    void save();
    void edit(nlohmann::json held);

    [[nodiscard]] const std::string& name() const { return part_.name; }
    [[nodiscard]] const nlohmann::json& held() const { return held_; }
    [[nodiscard]] bool unsaved() const { return saved_ != held_; }
    [[nodiscard]] std::string file() const;
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    const ProjectPart& part_;
    std::filesystem::path root_;
    nlohmann::json held_;
    nlohmann::json saved_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
