#include "project/modules.hpp"

#include <algorithm>

#include "stagekit/utility/error.hpp"

namespace stageforge {

using stagekit::InstalledPlugin;
using stagekit::PluginState;

namespace {

std::string whyUnused(const Module& module) {
    switch (module.state) {
        case Module::State::NeedsConsent: return "waits until you allow it in the Plugins tab";
        case Module::State::NeedsRestart: return "is used from the next start on";
        case Module::State::Failed: return "is not used: " + module.reason;
        case Module::State::Ready:
        case Module::State::Missing: break;
    }
    return {};
}

}  // namespace

void Modules::allow(const std::string& plugin) {
    const auto found = std::ranges::find_if(loaded_->plugins, [&](const InstalledPlugin& one) {
        return one.name == plugin && one.state == PluginState::NeedsConsent;
    });
    if (found == loaded_->plugins.end()) {
        stagekit::fail("there is no plugin called {} that waits to be allowed", plugin);
    }
    store_.allow(*found);
    allowed_.insert(plugin);
    read();
}

void Modules::read() {
    if (std::vector<Module> now = look(); now != list_) {
        list_ = std::move(now);
        ++revision_;
    }
}

bool Modules::anyMissing() const {
    return std::ranges::find(list_, Module::State::Missing, &Module::state) != list_.end();
}

bool Modules::isMissing(const std::string& id) const {
    const auto found = std::ranges::find(list_, id, &Module::id);
    return found != list_.end() && found->state == Module::State::Missing;
}

std::string Modules::whyNoGame(const std::string& id) const {
    std::string out;
    for (const Module& module : list_) {
        if (const std::string reason = whyUnused(module); !reason.empty()) {
            out += (out.empty() ? "The " : ". The ") + module.title + " plugin " + reason;
        }
    }
    return out.empty() ? "no plugin brings a game called " + id : out;
}

void Modules::addGames(const InstalledPlugin& plugin, std::vector<Module>& out) const {
    for (const auto& game : loaded_->games) {
        if (std::ranges::find(plugin.games, game->id()) == plugin.games.end()) {
            continue;
        }
        const std::string missing = game->missing();
        out.push_back({.id = game->id(),
                       .plugin = plugin.name,
                       .title = game->title(),
                       .about = plugin.about,
                       .version = plugin.version,
                       .state = missing.empty() ? Module::State::Ready : Module::State::Missing,
                       .reason = missing});
    }
}

Module Modules::notLoaded(const InstalledPlugin& plugin) const {
    Module out{.plugin = plugin.name,
               .title = plugin.title.empty() ? plugin.name : plugin.title,
               .about = plugin.about,
               .version = plugin.version,
               .state = Module::State::Failed,
               .reason = plugin.problem};
    if (plugin.state == PluginState::NeedsConsent) {
        out.state = allowed_.contains(plugin.name) ? Module::State::NeedsRestart
                                                   : Module::State::NeedsConsent;
    }
    return out;
}

std::vector<Module> Modules::look() const {
    std::vector<Module> out;
    for (const InstalledPlugin& plugin : loaded_->plugins) {
        if (plugin.state == PluginState::Ready) {
            addGames(plugin, out);
        } else {
            out.push_back(notLoaded(plugin));
        }
    }
    std::ranges::stable_sort(out, {}, &Module::state);
    return out;
}

}  // namespace stageforge
