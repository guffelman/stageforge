#include "project/plugins.hpp"

#include <algorithm>
#include <chrono>
#include <format>
#include <iterator>
#include <map>
#include <utility>

#include "project/plugin_copies.hpp"
#include "project/shaders.hpp"
#include "stagekit/framework/option_json.hpp"
#include "stagekit/project/scripts.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/process.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

constexpr std::string_view kIncoming = ".incoming";
constexpr std::string_view kRemoved = ".removed";
constexpr std::chrono::seconds kCheckEvery{2};
constexpr std::chrono::minutes kLongestDownload{15};

void checkPlugins(const json& held) {
    for (const json& plugin : held) {
        static_cast<void>(plugin.at("name").get<std::string>());
        static_cast<void>(plugin.at("on").get<bool>());
        for (const json& value : plugin.at("values")) {
            static_cast<void>(stagekit::readOptionValue(value));
        }
    }
}

stagekit::ScriptValues readValues(const json& in) {
    stagekit::ScriptValues out;
    for (const auto& [name, value] : in.items()) {
        out[name] = stagekit::readOptionValue(value);
    }
    return out;
}

bool hasSystem(const fs::path& folder) {
    return fs::is_regular_file(stagekit::scriptFile(folder, stagekit::kSystemScript));
}

fs::path cloneIn(const stagekit::TemporaryFolder& folder) { return folder.path() / "plugin"; }

stagekit::Command cloneOf(const std::string& address, const stagekit::TemporaryFolder& folder) {
    return {.program = "git",
            .arguments = {"-c", "http.lowSpeedLimit=1000", "-c", "http.lowSpeedTime=30", "clone",
                          "--depth", "1", "--", address, cloneIn(folder).string()},
            .folder = folder.path(),
            .output = {},
            .environment = {{"GIT_TERMINAL_PROMPT", "0"}}};
}

}  // namespace

const ProjectPart& pluginsPart() {
    static const ProjectPart plugins{"plugins", json::array(), checkPlugins,
                                     [](const json& held) { return held.empty(); }};
    return plugins;
}

void Plugins::useExtensions(stagekit::Extensions extensions) {
    extensions_ = std::move(extensions);
    features_.clear();
    for (const stagekit::Plugin& feature : extensions_.features()) {
        features_.push_back(featureEntry(feature.name));
    }
}

void Plugins::addDefaults() {
    if (!fs::is_directory(defaults_) || !part_.held().empty()) {
        return;
    }
    for (const auto& plugin : fs::directory_iterator(defaults_)) {
        if (plugin.is_directory()) {
            install(plugin.path());
        }
    }
}

bool Plugins::has(const std::string& name) const {
    return std::ranges::any_of(part_.held(),
                               [&](const json& one) { return one.at("name") == name; });
}

bool Plugins::isBuiltIn(const std::string& name) const {
    return extensions_.feature(name) && !fs::is_directory(extensions_.plugin(name));
}

json Plugins::entries() const {
    json out = json::array();
    std::map<std::string, json> changed;
    for (const json& one : part_.held()) {
        const auto name = one.at("name").get<std::string>();
        if (isBuiltIn(name)) {
            changed[name] = one;
        } else {
            out.push_back(one);
        }
    }
    for (const json& feature : features_) {
        const auto name = feature.at("name").get<std::string>();
        if (isBuiltIn(name)) {
            const auto found = changed.find(name);
            out.push_back(found == changed.end() ? feature : found->second);
        } else if (!has(name)) {
            out.push_back({{"name", name}, {"on", false}, {"values", json::object()}});
        }
    }
    return out;
}

json Plugins::featureEntry(const std::string& name) const {
    const auto folder = extensions_.feature(name);
    const bool isOn = !folder || !hasSystem(*folder);
    return {{"name", name}, {"on", isOn}, {"values", json::object()}};
}

void Plugins::edit(json entries) {
    std::erase_if(entries.get_ref<json::array_t&>(), [&](const json& one) {
        const auto name = one.at("name").get<std::string>();
        return isBuiltIn(name) && one == featureEntry(name);
    });
    part_.edit(std::move(entries));
}

void Plugins::copyFeature(const std::string& name) {
    const auto feature = extensions_.feature(name);
    if (!feature) {
        stagekit::fail("there is no built-in feature called {}", name);
    }
    install(*feature);
}

bool Plugins::isNeeded(const std::string& name) const {
    return std::ranges::any_of(list(), [&](const InstalledPlugin& plugin) {
        return std::ranges::find(plugin.about.needs, name, &stagekit::PluginNeed::name) !=
               plugin.about.needs.end();
    });
}

std::string Plugins::missingNeed(const stagekit::Plugin& plugin) const {
    for (const auto& [name, address] : plugin.needs) {
        if (!has(name) && !extensions_.feature(name)) {
            return std::format("{} needs the plugin {}. Add it from {}", plugin.title, name,
                               address);
        }
    }
    return "";
}

void Plugins::place(const std::string& name, const fs::path& from) {
    const fs::path folder = extensions_.plugin(name);
    const fs::path incoming = extensions_.plugin(kIncoming) / name;
    fs::remove_all(incoming);
    fs::create_directories(incoming.parent_path());
    try {
        fs::copy(from, incoming, fs::copy_options::recursive);
        fs::remove_all(incoming / ".git");
    } catch (const std::exception&) {
        fs::remove_all(incoming.parent_path());
        throw;
    }
    if (hasSystem(incoming) && !(has(name) && hasSystem(folder))) {
        turnOff(name);
    }
    const std::optional<fs::path> before =
        fs::exists(folder) ? std::optional(setAside(name)) : std::nullopt;
    try {
        fs::rename(incoming, folder);
    } catch (const std::exception&) {
        if (before) {
            fs::rename(*before, folder);
        }
        throw;
    }
    fs::remove_all(incoming.parent_path());
}

void Plugins::replace(const std::string& name, const fs::path& from) {
    const fs::path folder = extensions_.plugin(name);
    place(name, from);
    sources_.noteCopies(
        folder, refreshCopies(extensions_.root(), extensions_.plugin(kRemoved) / name, folder,
                              sources_.copies(folder)));
}

void Plugins::turnOff(const std::string& name) {
    part_.editSaved([&](json& held) {
        for (json& one : held) {
            if (one.at("name") == name) {
                one["on"] = false;
            }
        }
    });
}

void Plugins::install(const fs::path& from) { install(from, true); }

void Plugins::install(const fs::path& from, bool on) {
    stagekit::requireNoLinks(from);
    const stagekit::Plugin plugin = stagekit::readPlugin(from);
    const fs::path folder = extensions_.plugin(plugin.name);
    if (!fs::exists(folder) || !fs::equivalent(from, folder)) {
        if (has(plugin.name) && fs::is_directory(folder)) {
            replace(plugin.name, from);
        } else {
            place(plugin.name, from);
        }
        sources_.note(folder, from, defaults_);
        outdated_.erase(plugin.name);
    }
    removed_.erase(plugin.name);
    on = on && !hasSystem(folder);
    if (!has(plugin.name)) {
        json held = part_.held();
        held.push_back({{"name", plugin.name}, {"on", on}, {"values", json::object()}});
        part_.edit(std::move(held));
    }
    std::ranges::copy(plugin.needs, std::back_inserter(wanted_));
    const std::set<std::string> missing = missingCopies(extensions_.root(), folder);
    installed_(folder);
    sources_.noteCopies(folder, hashesOf(extensions_.root(), missing));
}

void Plugins::download(const std::string& address) {
    if (download_ != nullptr) {
        stagekit::fail("another plugin is still on its way");
    }
    startDownload(address, {});
}

void Plugins::startDownload(const std::string& address, const std::string& expected) {
    auto next = std::make_unique<Download>();
    next->address = address;
    next->expected = expected;
    next->began = std::chrono::steady_clock::now();
    next->git = std::make_unique<stagekit::Process>(cloneOf(address, next->folder));
    download_ = std::move(next);
}

void Plugins::dropLostUpdate() {
    if (download_ != nullptr && download_->isUpdate && !has(download_->expected)) {
        download_.reset();
    }
}

void Plugins::downloadNext() {
    while (!wanted_.empty() && download_ == nullptr) {
        const stagekit::PluginNeed next = std::move(wanted_.front());
        wanted_.pop_front();
        if (!has(next.name) && !next.address.empty() && !extensions_.feature(next.name)) {
            startDownload(next.address, next.name);
        }
    }
}

void Plugins::findOutdated() {
    const auto now = std::chrono::steady_clock::now();
    if (now - checked_ < kCheckEvery) {
        return;
    }
    checked_ = now;
    outdated_.clear();
    for (const json& plugin : part_.held()) {
        const auto name = plugin.at("name").get<std::string>();
        if (sources_.newer(extensions_.plugin(name), defaults_)) {
            outdated_.insert(name);
        }
    }
}

void Plugins::watch() {
    followUndo();
    findOutdated();
    dropLostUpdate();
    downloadNext();
    finishDownload();
}

void Plugins::finishDownload() {
    if (download_ == nullptr) {
        return;
    }
    const std::optional<int> code = download_->git->exitCode();
    if (!code) {
        if (std::chrono::steady_clock::now() - download_->began > kLongestDownload) {
            const std::string address = download_->address;
            download_.reset();
            stagekit::fail("git took too long to download {}, so it was stopped", address);
        }
        return;
    }
    const std::unique_ptr<Download> done = std::move(download_);
    if (*code != 0) {
        stagekit::fail("git could not download {}", done->address);
    }
    const fs::path clone = cloneIn(done->folder);
    const std::string name = stagekit::readPlugin(clone).name;
    if (!done->expected.empty() && name != done->expected) {
        stagekit::fail("the plugin {} was asked for, but {} was downloaded", done->expected, name);
    }
    install(clone, !isNeeded(name));
    sources_.noteGit(extensions_.plugin(name), done->address);
}

void Plugins::followUndo() {
    for (const json& one : part_.held()) {
        const auto name = one.at("name").get<std::string>();
        const fs::path folder = extensions_.plugin(name);
        const fs::path aside = extensions_.plugin(kRemoved) / name;
        const bool isLost = removed_.contains(name) || !extensions_.feature(name);
        if (isLost && !fs::exists(folder) && fs::is_directory(aside)) {
            fs::rename(aside, folder);
        }
    }
    for (const std::string& name : removed_) {
        if (!has(name) && fs::is_directory(extensions_.plugin(name))) {
            setAside(name);
        }
    }
}

void Plugins::remove(const std::string& name) {
    if (fs::is_directory(extensions_.plugin(name))) {
        setAside(name);
        removed_.insert(name);
    }
    json held = part_.held();
    std::erase_if(held.get_ref<json::array_t&>(),
                  [&](const json& one) { return one.at("name") == name; });
    part_.edit(std::move(held));
}

fs::path Plugins::setAside(const std::string& name) const {
    const fs::path removed = extensions_.plugin(kRemoved) / name;
    fs::remove_all(removed);
    fs::create_directories(removed.parent_path());
    fs::rename(extensions_.plugin(name), removed);
    return removed;
}

void Plugins::update(const std::string& name) {
    const fs::path folder = extensions_.plugin(name);
    if (const std::string address = sources_.gitAddress(folder); !address.empty()) {
        if (download_ != nullptr) {
            stagekit::fail("another plugin is still on its way");
        }
        startDownload(address, name);
        download_->isUpdate = true;
        return;
    }
    const auto source = sources_.newer(folder, defaults_);
    if (!source) {
        stagekit::fail("{} has no newer version to take", name);
    }
    if (stagekit::readPlugin(*source).name != name) {
        stagekit::fail("{} now holds another plugin", source->string());
    }
    install(*source);
}

void Plugins::addLibraries(const std::string& name, std::set<std::string>& added,
                           PluginParts& parts) const {
    if (!added.insert(name).second) {
        return;
    }
    const fs::path folder = extensions_.folder(name);
    const stagekit::Plugin plugin = stagekit::readPlugin(folder);
    if (const std::string problem = missingNeed(plugin); !problem.empty()) {
        stagekit::fail("{}", problem);
    }
    for (const stagekit::PluginNeed& need : plugin.needs) {
        addLibraries(need.name, added, parts);
    }
    for (auto& [file, data] : stagekit::readLibraries(folder, plugin)) {
        if (!parts.libraries.emplace(file, std::move(data)).second) {
            stagekit::fail("{} has {}, and another plugin has it too", plugin.title, file);
        }
    }
}

void Plugins::addShaders(std::map<std::string, std::string>& shaders) const {
    for (const json& plugin : entries()) {
        if (!plugin.at("on").get<bool>()) {
            continue;
        }
        const auto name = plugin.at("name").get<std::string>();
        for (const Shader& shader : shadersIn(extensions_.folder(name))) {
            if (shader.on) {
                shaders.try_emplace(shader.name, shaderTexts_.read(shader.file));
            }
        }
    }
}

PluginParts Plugins::parts() const {
    PluginParts out;
    std::set<std::string> added;
    for (const json& plugin : entries()) {
        if (!plugin.at("on").get<bool>()) {
            continue;
        }
        const auto name = plugin.at("name").get<std::string>();
        const fs::path folder = extensions_.folder(name);
        const fs::path script = stagekit::scriptFile(folder, stagekit::kSystemScript);
        if (fs::is_regular_file(script)) {
            out.systems[name] = {stagekit::readText(script), readValues(plugin.at("values"))};
        }
        for (const auto& [use, text] : stagekit::readScripts(folder / stagekit::kItemUses)) {
            out.itemUses[std::format("{}/{}", name, use)] = text;
        }
        addLibraries(name, added, out);
    }
    return out;
}

std::vector<std::string> Plugins::namesOn() const {
    std::vector<std::string> out;
    for (const json& plugin : entries()) {
        if (plugin.at("on").get<bool>()) {
            out.push_back(plugin.at("name").get<std::string>());
        }
    }
    return out;
}

std::vector<InstalledPlugin> Plugins::list() const {
    std::vector<InstalledPlugin> out;
    for (const json& plugin : entries()) {
        const auto name = plugin.at("name").get<std::string>();
        try {
            const auto plugin = stagekit::readPlugin(extensions_.folder(name));
            out.push_back({plugin, missingNeed(plugin), isBuiltIn(name), outdated_.contains(name),
                           !sources_.gitAddress(extensions_.plugin(name)).empty()});
        } catch (const stagekit::Error& error) {
            out.push_back({{.name = name, .title = name}, error.what()});
        }
    }
    return out;
}

}  // namespace stageforge
