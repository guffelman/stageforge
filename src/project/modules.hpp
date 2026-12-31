#pragma once

#include <memory>
#include <set>
#include <string>
#include <vector>

#include "stagekit/plugin/plugin_store.hpp"

namespace stageforge {

struct Module {
    enum class State { Ready, Missing, NeedsConsent, NeedsRestart, Failed };

    std::string id;
    std::string plugin;
    std::string title;
    std::string about;
    std::string version;
    State state = State::Ready;
    std::string reason;
    bool operator==(const Module&) const = default;
};

class Modules {
public:
    Modules(std::shared_ptr<const stagekit::Loaded> loaded, stagekit::PluginStore store)
        : loaded_(std::move(loaded)), store_(std::move(store)) {
        read();
    }

    void read();
    void allow(const std::string& plugin);

    [[nodiscard]] const std::vector<Module>& list() const { return list_; }
    [[nodiscard]] bool anyMissing() const;
    [[nodiscard]] bool isMissing(const std::string& id) const;
    [[nodiscard]] std::string whyNoGame(const std::string& id) const;
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    [[nodiscard]] std::vector<Module> look() const;
    void addGames(const stagekit::InstalledPlugin& plugin, std::vector<Module>& out) const;
    [[nodiscard]] Module notLoaded(const stagekit::InstalledPlugin& plugin) const;

    std::shared_ptr<const stagekit::Loaded> loaded_;
    stagekit::PluginStore store_;
    std::set<std::string> allowed_;
    std::vector<Module> list_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
