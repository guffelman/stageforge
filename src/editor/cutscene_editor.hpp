#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>

#include "assets/loader.hpp"
#include "courage/mod/mod.hpp"
#include "courage/stage/cutscene.hpp"
#include "project/part_editor.hpp"
#include "scene/level.hpp"

namespace stageforge {

[[nodiscard]] const ProjectPart& cutscenesPart();

[[nodiscard]] stagekit::Vec3 castHome(const Object& object);

struct ShotId {
    unsigned number = 0;
    std::size_t shot = 0;
};

struct HomeMove {
    std::string actor;
    stagekit::Vec3 from;
    stagekit::Vec3 to;
};

struct ShotEnd {
    ShotId id;
    bool last = false;
};

class CutsceneEditor {
public:
    explicit CutsceneEditor(Loader& loader) : loader_(loader) {}

    void watch(const std::vector<std::string>& gameStages);
    void show(ArchivesRead& read);
    void makeAgain() { asked_.clear(); }
    void addTo(stagekit::Mod& mod) const;

    void add(const std::string& name, unsigned number, const std::string& stage,
             const stagekit::CameraView& view);
    void addShot(unsigned number, const stagekit::CameraView& view);
    void setView(const ShotEnd& end, const stagekit::CameraView& view);
    void addToCast(const ShotId& shot, const Object& object);
    void setSpot(const ShotId& shot, std::optional<std::size_t> part, const std::string& move,
                 const stagekit::Vec3& position, float yaw);
    bool moveHomes(const std::string& stage, const std::vector<HomeMove>& moves);
    [[nodiscard]] stagekit::Cutscene scene(unsigned number) const;

    [[nodiscard]] PartEditor& part() { return part_; }
    [[nodiscard]] const PartEditor& part() const { return part_; }
    [[nodiscard]] std::vector<stagekit::Cutscene> scenes() const;
    [[nodiscard]] std::vector<stagekit::SpokenLine> lines() const;
    [[nodiscard]] bool ready() const { return archives_.size() == asked_.size(); }
    void requireBuilt() const;

private:
    Loader& loader_;
    PartEditor part_{cutscenesPart()};
    std::vector<std::string> asked_;
    std::map<std::string, stagekit::Bytes> archives_;
};

}  // namespace stageforge
