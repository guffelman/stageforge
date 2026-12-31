#pragma once

#include <chrono>
#include <deque>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <nlohmann/json.hpp>
#include <set>
#include <string>
#include <vector>

#include "project/part_editor.hpp"
#include "project/plugin_sources.hpp"
#include "project/shaders.hpp"
#include "stagekit/framework/plugin.hpp"
#include "stagekit/framework/script_place.hpp"
#include "stagekit/project/extensions.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/process.hpp"

namespace stageforge {

[[nodiscard]] const ProjectPart& pluginsPart();

struct InstalledPlugin {
    stagekit::Plugin about;
    std::string problem;
    bool isBuiltIn = false;
    bool isOutdated = false;
    bool isFromGit = false;
};

struct PluginParts {
    std::map<std::string, stagekit::ModSystem> systems;
    std::map<std::string, std::string> itemUses;
    std::map<std::string, stagekit::Bytes> libraries;
};

class Plugins {
public:
    using Installed = std::function<void(const std::filesystem::path& folder)>;

    explicit Plugins(Installed installed) : installed_(std::move(installed)) {}

    void setProject(stagekit::Extensions extensions) {
        useExtensions(std::move(extensions));
        wanted_.clear();
        outdated_.clear();
        removed_.clear();
        download_.reset();
        checked_ = {};
    }
    void useExtensions(stagekit::Extensions extensions);
    void setDefaults(const std::filesystem::path& folder) { defaults_ = folder; }
    void setSources(const std::filesystem::path& file) { sources_ = PluginSources(file); }
    void addDefaults();
    void install(const std::filesystem::path& from);
    void copyFeature(const std::string& name);
    void edit(nlohmann::json entries);
    void download(const std::string& address);
    void remove(const std::string& name);
    void update(const std::string& name);
    void watch();
    void addShaders(std::map<std::string, std::string>& shaders) const;

    [[nodiscard]] const stagekit::Extensions& extensions() const { return extensions_; }
    [[nodiscard]] PartEditor& part() { return part_; }
    [[nodiscard]] const PartEditor& part() const { return part_; }
    [[nodiscard]] nlohmann::json entries() const;
    [[nodiscard]] PluginParts parts() const;
    [[nodiscard]] std::vector<InstalledPlugin> list() const;
    [[nodiscard]] std::vector<std::string> namesOn() const;
    [[nodiscard]] const std::set<std::string>& outdated() const { return outdated_; }

private:
    struct Download {
        std::string address;
        std::string expected;
        bool isUpdate = false;
        std::chrono::steady_clock::time_point began;
        stagekit::TemporaryFolder folder;
        std::unique_ptr<stagekit::Process> git;
    };

    void install(const std::filesystem::path& from, bool on);
    void replace(const std::string& name, const std::filesystem::path& from);
    void place(const std::string& name, const std::filesystem::path& from);
    void startDownload(const std::string& address, const std::string& expected);
    void finishDownload();
    void followUndo();
    void dropLostUpdate();
    void addLibraries(const std::string& name, std::set<std::string>& added,
                      PluginParts& parts) const;
    void downloadNext();
    void findOutdated();
    std::filesystem::path setAside(const std::string& name) const;
    void turnOff(const std::string& name);
    [[nodiscard]] bool has(const std::string& name) const;
    [[nodiscard]] bool isBuiltIn(const std::string& name) const;
    [[nodiscard]] nlohmann::json featureEntry(const std::string& name) const;
    [[nodiscard]] bool isNeeded(const std::string& name) const;
    [[nodiscard]] std::string missingNeed(const stagekit::Plugin& plugin) const;

    Installed installed_;
    stagekit::Extensions extensions_;
    std::vector<nlohmann::json> features_;
    std::filesystem::path defaults_;
    PartEditor part_{pluginsPart()};
    PluginSources sources_;
    mutable ShaderTexts shaderTexts_;
    std::set<std::string> outdated_;
    std::chrono::steady_clock::time_point checked_;
    std::deque<stagekit::PluginNeed> wanted_;
    std::set<std::string> removed_;
    std::unique_ptr<Download> download_;
};

}  // namespace stageforge
