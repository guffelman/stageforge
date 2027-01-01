#pragma once

#include <filesystem>
#include <functional>
#include <nlohmann/json.hpp>
#include <string>
#include <utility>

#include "project/project_part.hpp"
#include "project/writer.hpp"

namespace stageforge {

class PartEditor {
public:
    explicit PartEditor(const ProjectPart& part) : part_(part), held_(part.empty), saved_(held_) {}

    void setProject(const std::filesystem::path& root, nlohmann::json held);
    void save();
    void edit(nlohmann::json held);
    void editSaved(const std::function<void(nlohmann::json& held)>& change);

    [[nodiscard]] const std::string& name() const { return part_.name; }
    [[nodiscard]] std::string fileName() const { return part_.file(); }
    [[nodiscard]] const nlohmann::json& held() const { return held_; }
    [[nodiscard]] bool unsaved() const { return saved_ != held_; }
    [[nodiscard]] Writer writer() const;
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
