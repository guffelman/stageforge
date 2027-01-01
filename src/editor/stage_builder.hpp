#pragma once

#include <filesystem>
#include <future>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "assets/loader.hpp"
#include "courage/level/custom_stage.hpp"
#include "project/writer.hpp"
#include "scene/level.hpp"

namespace stageforge {

class StageBuilder {
public:
    StageBuilder(Loader& loader, const Scene& scene) : loader_(loader), scene_(scene) {}

    void clear();
    void setStage(const std::filesystem::path& folder, const StageBuilt& built);
    void setProblems(std::vector<std::string> problems) { problems_ = std::move(problems); }
    void setGameStage(const std::filesystem::path& folder);
    void rebuildIfChanged();
    void draftRooms();
    void watch();
    void remake();
    void finishRemake() const;

    [[nodiscard]] std::shared_ptr<const level::CustomStage> stage() const { return stage_; }
    [[nodiscard]] bool isCustom() const { return stage_ != nullptr; }
    [[nodiscard]] const std::vector<std::string>& problems() const { return problems_; }
    [[nodiscard]] Writer writer() const;
    [[nodiscard]] level::StageFiles files(const Scene& saved);
    [[nodiscard]] level::StageFiles remade(const Scene& saved);
    [[nodiscard]] bool isRemade() const { return isRemade_; }
    [[nodiscard]] unsigned remakes() const { return remakes_; }

private:
    struct Finished {
        std::vector<Object> objects;
        level::FileTimes times;
        level::StageFiles files;
    };

    [[nodiscard]] static Finished make(const std::filesystem::path& folder,
                                       std::vector<Object> objects, level::StageCache& cache);
    void rebuild();
    void finish();

    Loader& loader_;
    const Scene& scene_;
    std::filesystem::path folder_;
    std::shared_ptr<const level::CustomStage> stage_;
    std::vector<std::string> problems_;
    bool inGameStage_ = false;
    std::vector<Object> built_;
    std::vector<Object> drafted_;
    level::FileTimes times_;
    Finished finished_;
    std::future<Finished> making_;
    std::filesystem::path makingFolder_;
    bool isStale_ = false;
    bool isRemade_ = false;
    unsigned remakes_ = 0;
};

}  // namespace stageforge
