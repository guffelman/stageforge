#include "ui/topics/topics.hpp"

namespace stageforge {

using nlohmann::json;

void addTalks(const UiPorts& ui, Editor& editor) {
    TalkEditor& talks = editor.document().talks();
    ui.commands.add("editTalk", [&](const json& in) { talks.edit(in.at("talk")); });
    ui.commands.add("removeTalk",
                    [&](const json& in) { talks.remove(in.at("number").get<unsigned>()); });
    ui.feed.watch(
        [&] { return talks.revision(); },
        [&] {
            return json{{"type", "talks"}, {"talks", talks.talks()}, {"problem", talks.problem()}};
        });
}

}  // namespace stageforge
