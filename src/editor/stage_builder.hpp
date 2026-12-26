#pragma once

#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "assets/custom_stage.hpp"
#include "assets/loader.hpp"

namespace stageforge {

[[nodiscard]] std::optional<StageFiles> buildClosedStage(const std::filesystem::path& folder,
                                                         StageCache& cache);

class StageBuilder {
public:
    StageBuilder(Loader& loader, const Scene& scene) : loader_(loader), scene_(scene) {}

    void clear();
    void setStage(const std::filesystem::path& folder, const StageBuilt& built);
    void setGameStage(const std::filesystem::path& folder);
    void rebuildIfChanged();
    void draftRooms();
    void watch();

    [[nodiscard]] std::shared_ptr<const CustomStage> stage() const { return stage_; }
    [[nodiscard]] bool isCustom() const { return stage_ != nullptr; }
    void save() const;
    [[nodiscard]] StageFiles files(const Scene& saved);

private:
    struct Finished {
        std::vector<Object> objects;
        FileTimes times;
        StageFiles files;
    };

    void rebuild();
    void finish();

    Loader& loader_;
    const Scene& scene_;
    std::filesystem::path folder_;
    std::shared_ptr<const CustomStage> stage_;
    bool inGameStage_ = false;
    std::vector<Object> built_;
    std::vector<Object> drafted_;
    FileTimes times_;
    Finished finished_;
};

}  // namespace stageforge
