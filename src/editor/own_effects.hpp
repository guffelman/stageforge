#pragma once

#include <filesystem>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>

#include "courage/stage/own_effects.hpp"
#include "editor/mod_parts.hpp"
#include "project/part_editor.hpp"
#include "stagekit/import/file_time.hpp"

namespace stageforge {

class OwnEffects {
public:
    void setFiles(std::shared_ptr<const stagekit::ParticleFiles> files);
    void watch(const std::filesystem::path& assets);

    [[nodiscard]] PartEditor& part() { return part_; }
    [[nodiscard]] const PartEditor& part() const { return part_; }
    void requireBuilt() const;
    [[nodiscard]] std::string nameOf(unsigned number) const;
    [[nodiscard]] const std::shared_ptr<const stagekit::EffectSet>& effects() const {
        return effects_;
    }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    struct Seen {
        unsigned revision = 0;
        std::set<std::pair<std::filesystem::path, stagekit::FileTime>> pictures;
        bool operator==(const Seen&) const = default;
    };

    PartEditor part_{effectsPart()};
    std::shared_ptr<const stagekit::ParticleFiles> files_;
    std::shared_ptr<const stagekit::EffectSet> effects_;
    std::optional<Seen> seen_;
    std::string problem_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
