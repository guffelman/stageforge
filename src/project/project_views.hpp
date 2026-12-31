#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>

#include "stagekit/utility/math.hpp"

namespace stageforge {

struct StageView {
    stagekit::Vec3 eye;
    float yaw = 0;
    float pitch = 0;
    float hour = 0;
    std::optional<unsigned> room;
    std::optional<unsigned> layer;
    bool operator==(const StageView&) const = default;
};

class ProjectViews {
public:
    explicit ProjectViews(const std::filesystem::path& project);

    void keep(const std::string& stage, const StageView& view);
    void setTab(const std::string& tab) { tab_ = tab; }
    void write();

    [[nodiscard]] const StageView* find(const std::string& stage) const;
    [[nodiscard]] const std::string& stage() const { return stage_; }
    [[nodiscard]] const std::string& tab() const { return tab_; }
    [[nodiscard]] const std::string& problem() const { return problem_; }

private:
    void read();

    std::filesystem::path file_;
    std::map<std::string, StageView> views_;
    std::string stage_;
    std::string tab_;
    std::string problem_;
    bool canWrite_ = true;
};

}  // namespace stageforge
