#pragma once

#include <filesystem>
#include <future>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "courage/mod/creature_moves.hpp"
#include "courage/mod/creature_sounds.hpp"
#include "scene/level.hpp"
#include "stagekit/framework/script_info.hpp"
#include "stagekit/import/file_time.hpp"
#include "stagekit/project/extensions.hpp"

namespace stageforge {

[[nodiscard]] stagekit::CreatureMoves creatureMoves(const std::filesystem::path& stage,
                                                    const stagekit::Extensions& extensions,
                                                    const std::string& script,
                                                    const stagekit::ScriptValues& values);

[[nodiscard]] std::vector<stagekit::SoundMoment> creatureSounds(
    const std::filesystem::path& stage, const stagekit::Extensions& extensions,
    const std::string& script);

struct CreatureReport {
    std::vector<std::string> problems;
    std::vector<std::string> clips;
};

using CreatureReports = std::map<ObjectId, CreatureReport>;

class CreatureChecks {
public:
    void watch(const Scene& scene, const std::filesystem::path& stage,
               const stagekit::Extensions& extensions, unsigned files,
               std::set<std::string> sounds);

    [[nodiscard]] const CreatureReports& reports() const { return reports_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    struct Subject {
        std::filesystem::path model;
        stagekit::FileTime changed;
        std::string script;
        stagekit::ScriptValues values;
        float scale = 1;
        bool operator==(const Subject&) const = default;
    };
    struct Task {
        std::filesystem::path stage;
        stagekit::Extensions extensions;
        unsigned files = 0;
        std::set<std::string> sounds;
        std::map<ObjectId, Subject> subjects;
        bool operator==(const Task&) const = default;
    };

    [[nodiscard]] static CreatureReport check(const Task& task, const Subject& subject);
    [[nodiscard]] static CreatureReports checkAll(const Task& task);

    Task task_;
    std::future<CreatureReports> checking_;
    CreatureReports reports_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
