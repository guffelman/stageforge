#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "assets/custom_stage.hpp"
#include "assets/loader.hpp"

namespace stageforge {

class StageBuilder {
public:
    StageBuilder(Loader& loader, const Scene& scene) : loader_(loader), scene_(scene) {}

    void clear();
    void setStage(const std::filesystem::path& folder, const StageBuilt& built);
    void setGameStage(const std::filesystem::path& folder);
    void rebuildIfChanged();
    void watch();

    [[nodiscard]] bool isCustom() const { return stage_ != nullptr; }
    void save() const;
    [[nodiscard]] std::map<std::string, stagekit::Bytes> files(const Scene& saved);

private:
    [[nodiscard]] std::vector<Object> ownObjects() const;
    void rebuild();

    Loader& loader_;
    const Scene& scene_;
    std::filesystem::path folder_;
    std::shared_ptr<const CustomStage> stage_;
    bool inGameStage_ = false;
    std::vector<Object> built_;
    FileTimes times_;
    StageCache cache_;
};

}  // namespace stageforge
