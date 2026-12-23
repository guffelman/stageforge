#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "assets/custom_stage.hpp"
#include "assets/loader.hpp"
#include "utility/file_time.hpp"

namespace stageforge {

class StageBuilder {
public:
    StageBuilder(Loader& loader, const Scene& scene) : loader_(loader), scene_(scene) {}

    void clear();
    void setStage(const std::filesystem::path& folder, const StageBuilt& built);
    void rebuildIfChanged();
    void watch();

    [[nodiscard]] bool active() const { return stage_ != nullptr; }
    [[nodiscard]] std::string title() const { return stage_->stage.title(); }
    void save() const;
    [[nodiscard]] std::map<std::string, stagekit::Bytes> files();

private:
    [[nodiscard]] std::vector<Object> ownObjects() const;
    void rebuild();
    void readTimes();

    Loader& loader_;
    const Scene& scene_;
    std::filesystem::path folder_;
    std::shared_ptr<const CustomStage> stage_;
    std::vector<Object> built_;
    std::map<std::filesystem::path, FileTime> times_;
    StageCache cache_;
};

}  // namespace stageforge
