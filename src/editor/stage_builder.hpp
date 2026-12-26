#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "assets/loader.hpp"
#include "scene/level.hpp"
#include "stagekit/level/custom_stage.hpp"

namespace stageforge {

class StageBuilder {
public:
    StageBuilder(Loader& loader, const Scene& scene) : loader_(loader), scene_(scene) {}

    void clear();
    void setStage(const std::filesystem::path& folder, const StageBuilt& built);
    void setGameStage(const std::filesystem::path& folder);
    void rebuildIfChanged();
    void draftRooms();
    void watch();

    [[nodiscard]] std::shared_ptr<const level::CustomStage> stage() const { return stage_; }
    [[nodiscard]] bool isCustom() const { return stage_ != nullptr; }
    void save() const;
    [[nodiscard]] level::StageFiles files(const Scene& saved);

private:
    struct Finished {
        std::vector<Object> objects;
        level::FileTimes times;
        level::StageFiles files;
    };

    void rebuild();
    void finish();

    Loader& loader_;
    const Scene& scene_;
    std::filesystem::path folder_;
    std::shared_ptr<const level::CustomStage> stage_;
    bool inGameStage_ = false;
    std::vector<Object> built_;
    std::vector<Object> drafted_;
    level::FileTimes times_;
    Finished finished_;
};

}  // namespace stageforge
