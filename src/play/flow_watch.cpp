#include "play/flow_watch.hpp"

#include <chrono>
#include <memory>
#include <utility>

#include "luauflow/api.h"
#include "stagekit/link/flow_seen.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

std::string watchedCopy(const std::string& text, const std::string& recorder) {
    const std::unique_ptr<const char, decltype(&luauflow_free)> copy(
        luauflow_watch(text.data(), text.size(), recorder.c_str()), &luauflow_free);
    return copy ? std::string(copy.get()) : text;
}

}  // namespace

FlowWatch::FlowWatch()
    : version_(static_cast<unsigned>(std::chrono::duration_cast<std::chrono::seconds>(
                                         std::chrono::system_clock::now().time_since_epoch())
                                         .count())) {}

void FlowWatch::follow(const std::filesystem::path& script) {
    if (script_ != script) {
        script_ = script;
        text_.clear();
        copy_.clear();
    }
}

void FlowWatch::read() {
    std::string text = stagekit::readText(script_);
    if (text == text_) {
        return;
    }
    text_ = std::move(text);
    copy_ = watchedCopy(text_, stagekit::flowRecorder(script_.stem().string(), ++version_));
}

stagekit::Mod FlowWatch::prepare(stagekit::Mod mod) {
    if (!std::filesystem::is_regular_file(script_)) {
        return mod;
    }
    read();
    const auto replace = [&](std::string& code) {
        if (code == text_) {
            code = copy_;
        }
    };
    const auto replaceAll = [&](std::map<std::string, std::string>& scripts) {
        for (auto& [name, code] : scripts) {
            replace(code);
        }
    };
    replaceAll(mod.actorScripts);
    replaceAll(mod.itemUses);
    for (stagekit::StageMod& stage : mod.stages) {
        replaceAll(stage.scripts);
    }
    for (auto& [name, system] : mod.systems) {
        replace(system.script);
    }
    return mod;
}

}  // namespace stageforge
