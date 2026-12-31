#include <filesystem>
#include <functional>
#include <set>
#include <string>
#include <string_view>

#include "courage/level/stage_edits.hpp"
#include "courage/level/stage_file.hpp"
#include "scene/level.hpp"
#include "stagekit/project/project_versions.hpp"
#include "stagekit/utility/error.hpp"
#include "ui/session.hpp"
#include "ui/topics/topics.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
using stagekit::changesBetween;
using stagekit::FileChanges;
using stagekit::KeptFiles;
using stagekit::ProjectVersion;
using stagekit::ProjectVersions;

constexpr std::string_view kBuilt = "built";

ProjectVersions versionsOf(const Editor& editor) {
    return ProjectVersions(editor.document().project().root());
}

json changesJson(const FileChanges& changes) {
    return {{"added", changes.added}, {"changed", changes.changed}, {"removed", changes.removed}};
}

json versionsMessage(const ProjectVersions& versions) {
    const std::vector<ProjectVersion> all = versions.all();
    json out = json::array();
    for (std::size_t at = 0; at < all.size(); ++at) {
        const KeptFiles before = at + 1 < all.size() ? all[at + 1].files : KeptFiles();
        out.push_back({{"id", all[at].id},
                       {"title", all[at].title},
                       {"when", all[at].when},
                       {"automatic", all[at].automatic},
                       {"files", all[at].files.size()},
                       {"changes", changesJson(changesBetween(before, all[at].files))}});
    }
    const KeptFiles last = all.empty() ? KeptFiles() : all.front().files;
    return {{"type", "versions"},
            {"versions", std::move(out)},
            {"now", changesJson(changesBetween(last, versions.filesNow()))}};
}

struct StillBuilt {
    std::set<std::string> stages;
    std::string problem;
};

StillBuilt dropBuilt(const level::Project& project, const FileChanges& changes) {
    StillBuilt out;
    std::set<std::string> stages;
    for (const auto* paths : {&changes.added, &changes.changed, &changes.removed}) {
        for (const std::string& path : *paths) {
            stages.insert(std::filesystem::path(path).begin()->string());
        }
    }
    for (const std::string& stage : stages) {
        const std::filesystem::path folder = project.root() / stage;
        if (level::isCustomStage(folder) ||
            std::filesystem::is_regular_file(folder / level::kStageEditsFile)) {
            try {
                std::filesystem::remove_all(folder / kBuilt);
            } catch (const std::filesystem::filesystem_error& error) {
                out.stages.insert(stage);
                out.problem = error.what();
            }
        }
    }
    return out;
}

json noVersions() {
    return {{"type", "versions"}, {"versions", json::array()}, {"now", changesJson({})}};
}

}  // namespace

void addVersions(const UiPorts& ui, Editor& editor, Playtest& playtest, Session& session) {
    const auto show = [&] {
        const bool isSaved = editor.document().project().isSaved();
        ui.feed.send(isSaved ? versionsMessage(versionsOf(editor)) : noVersions());
    };
    const auto restore = [&, show](const std::function<void(const ProjectVersions&)>& change) {
        const ProjectVersions versions = versionsOf(editor);
        const KeptFiles before = versions.filesNow();
        editor.document().noteOutdated();
        std::string problem;
        try {
            change(versions);
        } catch (const std::exception& error) {
            problem = error.what();
        }
        const KeptFiles now = versions.filesNow();
        if (now == before && !problem.empty()) {
            stagekit::fail("{}", problem);
        }
        const StillBuilt still =
            dropBuilt(editor.document().project(), changesBetween(before, now));
        session.openProject(editor.document().project().file());
        for (const std::string& stage : still.stages) {
            if (editor.document().project().has(stage)) {
                editor.document().noteUnbuilt(stage);
            }
        }
        show();
        if (!problem.empty()) {
            stagekit::fail("{}", problem);
        }
        if (!still.problem.empty()) {
            stagekit::fail(
                "The version is back, but the files made from it before could not be removed. "
                "Save to make them again: {}",
                still.problem);
        }
    };
    const auto mayGoBack = [&](const json& in) {
        if (!session.mayLeave(in) || !session.mayStopGame(in)) {
            return false;
        }
        playtest.stop();
        return true;
    };
    ui.commands.add("showVersions", [show](const json&) { show(); });
    ui.commands.add("keepVersion", [&, show](const json& in) {
        const auto title = in.at("title").get<std::string>();
        const auto tell = [&](bool isKept) {
            ui.feed.send({{"type", "versionKept"}, {"kept", isKept}});
        };
        try {
            if (editor.document().unsaved()) {
                session.save();
            }
            versionsOf(editor).keep(title);
        } catch (const std::exception&) {
            tell(false);
            throw;
        }
        tell(true);
        show();
        ui.feed.say("Kept the version \"" + title + "\"");
    });
    ui.commands.add("goBackTo", [&, mayGoBack, restore](const json& in) {
        if (mayGoBack(in)) {
            const int id = in.at("id").get<int>();
            restore([id](const ProjectVersions& versions) { versions.goBack(id); });
            ui.feed.say("Went back. What you had is kept at the top of the list");
        }
    });
    ui.commands.add("bringBack", [&, mayGoBack, restore](const json& in) {
        if (mayGoBack(in)) {
            const auto file = in.at("file").get<std::string>();
            const int id = in.at("id").get<int>();
            restore([&](const ProjectVersions& versions) { versions.bringBack(id, file); });
            ui.feed.say("Brought back " + file);
        }
    });
    ui.commands.add("forgetVersion", [&, show](const json& in) {
        versionsOf(editor).forget(in.at("id").get<int>());
        show();
    });
}

}  // namespace stageforge
