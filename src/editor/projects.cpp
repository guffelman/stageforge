#include "editor/projects.hpp"

#include <format>
#include <utility>

#include "assets/custom_stage.hpp"

namespace stageforge {

Projects::Projects(std::filesystem::path root, std::filesystem::path groundModel)
    : root_(std::move(root)), groundModel_(std::move(groundModel)) {}

std::filesystem::path Projects::folder(const std::string& stage) const { return root_ / stage; }

std::vector<std::string> Projects::customStages() const { return stageforge::customStages(root_); }

std::string Projects::create() const {
    for (int number = 1;; ++number) {
        const std::string name = std::format("OWN{:02}", number);
        if (!std::filesystem::exists(folder(name))) {
            createStage(folder(name), groundModel_);
            return name;
        }
    }
}

}  // namespace stageforge
