#pragma once

#include <deque>
#include <filesystem>
#include <functional>
#include <future>
#include <nlohmann/json.hpp>
#include <set>
#include <string>
#include <vector>

#include "project/part_editor.hpp"
#include "stagekit/framework/mod.hpp"
#include "stagekit/framework/plugin.hpp"
#include "stagekit/project/extensions.hpp"

namespace stageforge {

[[nodiscard]] const ProjectPart& pluginsPart();

struct InstalledPlugin {
    stagekit::Plugin about;
    std::string problem;
    bool isBuiltIn = false;
};

class Plugins {
public:
    using Installed = std::function<void(const std::filesystem::path& folder)>;

    explicit Plugins(Installed installed) : installed_(std::move(installed)) {}

    void setProject(stagekit::Extensions extensions) {
        useExtensions(std::move(extensions));
        wanted_.clear();
    }
    void useExtensions(stagekit::Extensions extensions) { extensions_ = std::move(extensions); }
    void setDefaults(const std::filesystem::path& folder) { defaults_ = folder; }
    void addDefaults();
    void install(const std::filesystem::path& from, bool on = true);
    void copyFeature(const std::string& name);
    void edit(nlohmann::json entries);
    void download(const std::string& address);
    void remove(const std::string& name);
    void watch();
    void addTo(stagekit::Mod& mod) const;

    [[nodiscard]] const stagekit::Extensions& extensions() const { return extensions_; }
    [[nodiscard]] PartEditor& part() { return part_; }
    [[nodiscard]] const PartEditor& part() const { return part_; }
    [[nodiscard]] nlohmann::json entries() const;
    [[nodiscard]] std::vector<InstalledPlugin> list() const;
    [[nodiscard]] std::vector<std::string> namesOn() const;

private:
    void addLibraries(const std::string& name, std::set<std::string>& added,
                      stagekit::Mod& mod) const;
    void downloadNext();
    [[nodiscard]] bool has(const std::string& name) const;
    [[nodiscard]] bool isBuiltIn(const std::string& name) const;
    [[nodiscard]] nlohmann::json featureEntry(const std::string& name) const;
    [[nodiscard]] bool isNeeded(const std::string& name) const;
    [[nodiscard]] std::string missingNeed(const stagekit::Plugin& plugin) const;

    Installed installed_;
    stagekit::Extensions extensions_;
    std::filesystem::path defaults_;
    PartEditor part_{pluginsPart()};
    std::deque<stagekit::PluginNeed> wanted_;
    std::string expected_;
    std::future<std::filesystem::path> download_;
};

}  // namespace stageforge
