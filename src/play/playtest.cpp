#include "play/playtest.hpp"

#include <algorithm>
#include <iostream>
#include <nlohmann/json.hpp>
#include <utility>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "utility/replace_file.hpp"

namespace stageforge {

using nlohmann::json;
namespace fs = std::filesystem;
namespace {

fs::path defaultProgram(const IFramework& framework) {
    for (const fs::path& path : framework.defaultPaths()) {
        try {
            if (fs::exists(path)) {
                return framework.findProgram(path);
            }
        } catch (const stagekit::Error& error) {
            std::cerr << error.what() << '\n';
        }
    }
    return {};
}

}  // namespace

Playtest::Playtest(Frameworks frameworks, PlayPaths paths)
    : frameworks_(std::move(frameworks)),
      paths_(std::move(paths)),
      framework_(frameworks_.at(0).get()) {
    try {
        read();
    } catch (const std::exception& error) {
        programs_.clear();
        std::cerr << settingsFile().string() << ": " << error.what() << '\n';
    }
}

fs::path Playtest::program() const {
    if (!paths_.program.empty()) {
        return framework_->findProgram(paths_.program);
    }
    const auto known = programs_.find(framework_->id());
    if (known != programs_.end() && fs::is_regular_file(known->second)) {
        return known->second;
    }
    return defaultProgram(*framework_);
}

void Playtest::setFramework(const std::string& id) {
    const auto found = std::ranges::find(frameworks_, id, &IFramework::id);
    if (found == frameworks_.end()) {
        stagekit::fail("there is no framework called {}", id);
    }
    framework_ = found->get();
    ++revision_;
    write();
}

void Playtest::setProgram(const fs::path& chosen) {
    programs_[framework_->id()] = framework_->findProgram(chosen).string();
    paths_.program.clear();
    ++revision_;
    write();
}

void Playtest::start(Mod mod, std::vector<fs::path> otherMods, const StartPoint& from,
                     const fs::path& program) {
    game_.start(*framework_, {std::move(mod), std::move(otherMods), from, program, paths_.disc,
                              paths_.data / "play" / framework_->id()});
}

void Playtest::read() {
    if (!fs::is_regular_file(settingsFile())) {
        return;
    }
    const json in = json::parse(stagekit::readText(settingsFile()));
    programs_ = in.at("programs").get<std::map<std::string, std::string>>();
    const auto found =
        std::ranges::find(frameworks_, in.at("framework").get<std::string>(), &IFramework::id);
    if (found != frameworks_.end()) {
        framework_ = found->get();
    }
}

void Playtest::write() const {
    const json out{{"framework", framework_->id()}, {"programs", programs_}};
    replaceText(settingsFile(), out.dump(2) + "\n");
}

}  // namespace stageforge
