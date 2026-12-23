#include "editor/projects.hpp"

#include <format>
#include <utility>

#include "assets/custom_stage.hpp"
#include "editor/shapes.hpp"
#include "utility/safe_path.hpp"

namespace stageforge {
namespace {

constexpr std::string_view kPaintsShape = "paints.glb";

}  // namespace

Projects::Projects(std::filesystem::path root, std::filesystem::path shapes, StageLight firstLight)
    : root_(std::move(root)), shapes_(std::move(shapes)), firstLight_(std::move(firstLight)) {}

std::filesystem::path Projects::folder(const std::string& stage) const {
    return stage.empty() ? root_ : safePath(root_, stage);
}

std::vector<std::string> Projects::customStages() const { return stageforge::customStages(root_); }

std::vector<std::filesystem::path> Projects::modsBeside(const std::string& stage) const {
    std::vector<std::filesystem::path> out;
    if (!std::filesystem::is_directory(root_)) {
        return out;
    }
    for (const auto& entry : std::filesystem::directory_iterator(root_)) {
        const std::filesystem::path mod = entry.path() / kModFolder;
        if (entry.path().filename() != stage && std::filesystem::is_directory(mod)) {
            out.push_back(mod);
        }
    }
    return out;
}

std::filesystem::path Projects::addShape(const std::string& stage, std::string_view file) const {
    const std::filesystem::path target = folder(stage) / "models" / file;
    std::filesystem::copy_file(shapes_ / file, target,
                               std::filesystem::copy_options::skip_existing);
    return target;
}

void Projects::addPaints(const std::string& stage) const { (void)addShape(stage, kPaintsShape); }

std::string Projects::create() const {
    for (int number = 1;; ++number) {
        const std::string name = std::format("OWN{:02}", number);
        if (!std::filesystem::exists(folder(name))) {
            createStage(folder(name), shapes_ / kPaintsShape, firstLight_);
            return name;
        }
    }
}

}  // namespace stageforge
