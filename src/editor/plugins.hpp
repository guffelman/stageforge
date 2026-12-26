#pragma once

#include <deque>
#include <filesystem>
#include <future>
#include <nlohmann/json.hpp>
#include <set>
#include <string>
#include <vector>

#include "editor/part_editor.hpp"
#include "editor/sound_editor.hpp"
#include "scene/level.hpp"
#include "stagekit/framework/mod.hpp"
#include "stagekit/framework/plugin.hpp"
#include "stagekit/level/creature_files.hpp"

namespace stageforge {

[[nodiscard]] const ProjectPart& pluginsPart();

struct InstalledPlugin {
    stagekit::Plugin about;
    std::string problem;
    bool isBuiltIn = false;
};

class Plugins {
public:
    Plugins(PartEditor& items, SoundEditor& sounds) : items_(items), sounds_(sounds) {}

    void setRoot(const std::filesystem::path& root) {
        root_ = root;
        wanted_.clear();
    }
    void setDefaults(const std::filesystem::path& folder) { defaults_ = folder; }
    void addDefaults();
    void install(const std::filesystem::path& from, bool on = true);
    void copyFeature(const std::string& name);
    void edit(nlohmann::json entries);
    void download(const std::string& address);
    void remove(const std::string& name);
    void watch();
    void addTo(stagekit::Mod& mod) const;

    [[nodiscard]] PartEditor& part() { return part_; }
    [[nodiscard]] const PartEditor& part() const { return part_; }
    [[nodiscard]] nlohmann::json entries() const;
    [[nodiscard]] std::vector<InstalledPlugin> list() const;

private:
    void addLibraries(const std::string& name, std::set<std::string>& added,
                      stagekit::Mod& mod) const;
    void downloadNext();
    [[nodiscard]] bool has(const std::string& name) const;
    [[nodiscard]] bool isBuiltIn(const std::string& name) const;
    [[nodiscard]] bool isNeeded(const std::string& name) const;
    [[nodiscard]] std::string missingNeed(const stagekit::Plugin& plugin) const;
    void addRigs(const std::string& plugin, stagekit::Mod& mod) const;

    PartEditor& items_;
    SoundEditor& sounds_;
    std::filesystem::path root_;
    std::filesystem::path defaults_;
    mutable level::CreatureCache rigs_;
    PartEditor part_{pluginsPart()};
    std::deque<stagekit::PluginNeed> wanted_;
    std::string expected_;
    std::future<std::filesystem::path> download_;
};

}  // namespace stageforge
