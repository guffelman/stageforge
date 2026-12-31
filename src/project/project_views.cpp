#include "project/project_views.hpp"

#include <format>
#include <iostream>
#include <utility>

#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_numbers.hpp"
#include "stagekit/utility/json_text.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr std::string_view kFile = "editor.json";
constexpr int kVersion = 1;

json toJson(const StageView& view) {
    return {{"eye", {view.eye.x, view.eye.y, view.eye.z}},
            {"yaw", view.yaw},
            {"pitch", view.pitch},
            {"hour", view.hour},
            {"room", stagekit::orNull(view.room)},
            {"version", stagekit::orNull(view.layer)}};
}

StageView readView(const json& in) {
    return {.eye = stagekit::readVec3(in.at("eye")),
            .yaw = stagekit::checkedNumber<float>(in.at("yaw")),
            .pitch = stagekit::checkedNumber<float>(in.at("pitch")),
            .hour = stagekit::checkedNumber<float>(in.at("hour")),
            .room = stagekit::readOptional(in.at("room")),
            .layer = stagekit::readOptional(in.at("version"))};
}

}  // namespace

ProjectViews::ProjectViews(const std::filesystem::path& project) : file_(project / kFile) {
    try {
        read();
    } catch (const std::exception& error) {
        views_.clear();
        stage_.clear();
        tab_.clear();
        problem_ = std::format("{} could not be read, so your last view is not kept: {}",
                               file_.string(), error.what());
    }
}

void ProjectViews::read() {
    if (!std::filesystem::exists(file_)) {
        return;
    }
    const json in = stagekit::parseJson(stagekit::readText(file_));
    if (in.at("version") != kVersion) {
        stagekit::fail("it was saved by another version of stageforge");
    }
    for (const auto& [stage, view] : in.at("stages").items()) {
        views_[stage] = readView(view);
    }
    stage_ = in.at("stage").get<std::string>();
    tab_ = in.at("tab").get<std::string>();
}

void ProjectViews::keep(const std::string& stage, const StageView& view) {
    views_[stage] = view;
    stage_ = stage;
}

void ProjectViews::write() {
    if (!problem_.empty() || !canWrite_) {
        return;
    }
    json stages = json::object();
    for (const auto& [stage, view] : views_) {
        stages[stage] = toJson(view);
    }
    const json out{
        {"version", kVersion}, {"stage", stage_}, {"tab", tab_}, {"stages", std::move(stages)}};
    try {
        stagekit::replaceText(file_, out.dump(2) + "\n");
    } catch (const std::exception& error) {
        canWrite_ = false;
        std::cerr << "your last view is not kept: " << error.what() << '\n';
    }
}

const StageView* ProjectViews::find(const std::string& stage) const {
    const auto found = views_.find(stage);
    return found != views_.end() ? &found->second : nullptr;
}

}  // namespace stageforge
