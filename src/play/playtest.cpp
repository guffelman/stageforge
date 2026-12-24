#include "play/playtest.hpp"

#include <algorithm>
#include <iostream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <utility>

#include "scene/angles.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {

using nlohmann::json;
namespace fs = std::filesystem;
namespace {

constexpr std::string_view kSettings = "play.json";
constexpr float kEyeHeight = 200;
constexpr float kLookHeight = 130;
constexpr float kEyeDistance = 400;

stagekit::StartPlace toPlace(const std::string& stage, const StartPoint& from) {
    const stagekit::Vec3 up{0, 1, 0};
    return {.stage = stage,
            .room = from.room,
            .layer = from.layer,
            .position = from.position,
            .angle = headingOf(from.facing),
            .camera = {.eye = from.position + up * kEyeHeight - from.facing * kEyeDistance,
                       .target = from.position + up * kLookHeight},
            .hour = from.hour};
}

ModFiles filesOf(const stagekit::Mod& mod) {
    ModFiles out{mod.overrides, mod.sounds, {mod.actorScripts, {}, mod.shaders}};
    for (const stagekit::StageMod& stage : mod.stages) {
        for (const auto& [path, data] : stage.overrides) {
            out.overrides.insert_or_assign(path, data);
        }
        if (!stage.scripts.empty()) {
            out.scripts.stages[stage.stage] = {stage.scripts, stage.placed};
        }
    }
    return out;
}

fs::path defaultProgram(const stagekit::IFramework& framework) {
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

Playtest::Playtest(stagekit::Frameworks frameworks, PlayPaths paths)
    : frameworks_(std::move(frameworks)),
      paths_(std::move(paths)),
      project_(paths_.data / "play"),
      framework_(frameworks_.at(0).get()),
      saves_(paths_.data / "saves.json", paths_.bundledSaves) {
    readSettings();
}

void Playtest::setProject(const fs::path& folder) {
    project_ = folder;
    readSettings();
    ++revision_;
}

void Playtest::readSettings() {
    const fs::path own = project_ / kSettings;
    const fs::path file = fs::is_regular_file(own) ? own : paths_.data / kSettings;
    try {
        read(file);
    } catch (const std::exception& error) {
        programs_.clear();
        std::cerr << file.string() << ": " << error.what() << '\n';
    }
    saves_.use(*framework_);
    readOptions();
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
    const auto found = std::ranges::find(frameworks_, id, &stagekit::IFramework::id);
    if (found == frameworks_.end()) {
        stagekit::fail("there is no framework called {}", id);
    }
    framework_ = found->get();
    saves_.use(*framework_);
    readOptions();
    ++revision_;
    write();
}

void Playtest::setProgram(const fs::path& chosen) {
    programs_[framework_->id()] = framework_->findProgram(chosen).string();
    paths_.program.clear();
    ++revision_;
    write();
}

void Playtest::start(stagekit::Mod mod, const std::string& stage, const StartPoint& from,
                     const fs::path& program) {
    held_ = filesOf(mod);
    packs_ = mod.texturePacks;
    game_.start(*framework_, {.mod = std::move(mod),
                              .start = toPlace(stage, from),
                              .program = program,
                              .disc = paths_.disc,
                              .home = home(),
                              .gameFiles = gameFiles(),
                              .save = saves_.chosen(),
                              .link = &link_});
}

void Playtest::move(const std::string& stage, const StartPoint& to) {
    if (game_.state() != GameProcess::State::Playing || !link_.connected()) {
        stagekit::fail("the game is not connected yet");
    }
    link_.go(toPlace(stage, to));
}

void Playtest::update() {
    game_.update();
    link_.update();
    if (std::exchange(wasConnected_, link_.connected()) && !wasConnected_) {
        readOptions();
    }
    if (std::exchange(visits_, link_.visits()) != link_.visits()) {
        game_.noteArrival();
    }
    for (const std::string& problem : link_.takeProblems()) {
        game_.addProblem(problem);
    }
}

void Playtest::readOptions() {
    options_ = framework_->readOptions(home());
    ++optionReads_;
}

const stagekit::GameOptions& Playtest::options() const {
    return link_.game().options ? *link_.game().options : options_;
}

unsigned Playtest::optionsRevision() const { return optionReads_ + link_.optionsHeard(); }

void Playtest::setOption(const std::string& id, const stagekit::OptionValue& value) {
    if (link_.connected()) {
        link_.setOption(id, value);
        return;
    }
    framework_->setOption(home(), id, value);
    readOptions();
}

void Playtest::runCode(const std::string& code) {
    answers_.push_back({.source = stagekit::LogLine::Source::Command, .text = "> " + code});
    if (!link_.connected()) {
        answers_.push_back({.source = stagekit::LogLine::Source::Command,
                            .level = stagekit::LogLine::Level::Error,
                            .text = "the game is not connected, press Play first"});
        return;
    }
    link_.runCode(code, [this](bool failed, const std::string& text) {
        if (!text.empty()) {
            answers_.push_back(
                {.source = stagekit::LogLine::Source::Command,
                 .level = failed ? stagekit::LogLine::Level::Error : stagekit::LogLine::Level::Info,
                 .text = text});
        }
    });
}

std::vector<stagekit::LogLine> Playtest::takeLines() {
    std::vector<stagekit::LogLine> lines = game_.takeLines();
    std::ranges::move(std::exchange(answers_, {}), std::back_inserter(lines));
    return lines;
}

void Playtest::refresh(const stagekit::Mod& mod) {
    if (game_.state() == GameProcess::State::Playing) {
        framework_->refresh(mod, home());
        held_ = filesOf(mod);
        if (packs_ != mod.texturePacks) {
            packs_ = mod.texturePacks;
            link_.reloadTextures();
        }
    }
}

bool Playtest::holdsOverrides(const stagekit::Mod& mod) const {
    return held_.overrides == filesOf(mod).overrides;
}

bool Playtest::holds(const stagekit::Mod& mod) const {
    return held_ == filesOf(mod) && packs_ == mod.texturePacks;
}

void Playtest::read(const fs::path& file) {
    if (!fs::is_regular_file(file)) {
        return;
    }
    const json in = json::parse(stagekit::readText(file));
    programs_ = in.at("programs").get<std::map<std::string, std::string>>();
    const auto found = std::ranges::find(frameworks_, in.at("framework").get<std::string>(),
                                         &stagekit::IFramework::id);
    if (found != frameworks_.end()) {
        framework_ = found->get();
    }
}

void Playtest::write() const {
    const json out{{"framework", framework_->id()}, {"programs", programs_}};
    for (const fs::path& folder : {paths_.data, project_}) {
        fs::create_directories(folder);
        stagekit::replaceText(folder / kSettings, out.dump(2) + "\n");
    }
}

}  // namespace stageforge
