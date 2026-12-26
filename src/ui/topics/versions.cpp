#include "scene/level.hpp"
#include "stagekit/level/project_versions.hpp"
#include "ui/session.hpp"
#include "ui/topics/topics.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
using stagekit::level::changesBetween;
using stagekit::level::FileChanges;
using stagekit::level::KeptFiles;
using stagekit::level::ProjectVersion;
using stagekit::level::ProjectVersions;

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

}  // namespace

void addVersions(const UiPorts& ui, Editor& editor, Playtest& playtest, Session& session) {
    const auto show = [&] { ui.feed.send(versionsMessage(versionsOf(editor))); };
    const auto reopen = [&, show] {
        session.openProject(editor.document().project().file());
        show();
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
        if (editor.document().unsaved()) {
            session.save();
        }
        versionsOf(editor).keep(title);
        show();
        ui.feed.say("Kept the version \"" + title + "\"");
    });
    ui.commands.add("goBackTo", [&, mayGoBack, reopen](const json& in) {
        if (mayGoBack(in)) {
            versionsOf(editor).goBack(in.at("id").get<int>());
            reopen();
            ui.feed.say("Went back. What you had is kept at the top of the list");
        }
    });
    ui.commands.add("bringBack", [&, mayGoBack, reopen](const json& in) {
        if (mayGoBack(in)) {
            const auto file = in.at("file").get<std::string>();
            versionsOf(editor).bringBack(in.at("id").get<int>(), file);
            reopen();
            ui.feed.say("Brought back " + file);
        }
    });
    ui.commands.add("forgetVersion", [&, show](const json& in) {
        versionsOf(editor).forget(in.at("id").get<int>());
        show();
    });
}

}  // namespace stageforge
