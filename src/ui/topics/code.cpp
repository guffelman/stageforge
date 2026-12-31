#include "scene/level.hpp"
#include "ui/topics/topics.hpp"

#include <memory>

#include "luauflow/api.h"
#include "project/shaders.hpp"
#include "stagekit/framework/option_json.hpp"
#include "stagekit/project/scripts.hpp"
#include "stagekit/utility/json_text.hpp"
#include "ui/open_file.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

constexpr std::string_view kEmptyActor = "local Script = {}\n\nreturn Script\n";
constexpr std::string_view kEmptyStage = "local Stage = {}\n\nreturn Stage\n";

bool isEmpty(const json& in) { return in.value("empty", false); }

void openScript(const UiPorts& ui, Document& document, const std::string& stage,
                const fs::path& file) {
    document.script().open({.stage = stage, .name = file.stem().string(), .file = file});
    document.files().scan();
    ui.feed.show("script");
}

void openShader(const UiPorts& ui, Document& document, const Shader& shader) {
    document.script().open({.kind = CodeKind::Shader, .name = shader.name, .file = shader.file});
    document.files().scan();
    ui.feed.show("script");
}

json scriptMessage(const ScriptEditor& editor) {
    const auto& script = editor.script();
    if (!script) {
        return {{"type", "script"}, {"script", nullptr}};
    }
    return {{"type", "script"},
            {"script",
             {{"shader", script->kind == CodeKind::Shader},
              {"stage", script->stage},
              {"name", script->name},
              {"text", script->text}}}};
}

json flowMessage(const std::string& text) {
    const std::unique_ptr<const char, decltype(&luauflow_free)> answer(
        luauflow_read(text.data(), text.size()), &luauflow_free);
    return {{"type", "flow"}, {"text", text}, {"answer", stagekit::parseJson(answer.get())}};
}

stagekit::ScriptTemplates templatesOf(const Playtest& playtest) {
    const stagekit::IGame& game = playtest.chosenGame();
    return stagekit::required(game.scripting(), game).templates();
}

}  // namespace

void addScripts(const UiPorts& ui, Editor& editor, const Playtest& playtest) {
    Document& document = editor.document();
    ui.commands.add("newScript", [&](const json& in) {
        openScript(
            ui, document, document.scene().stage(),
            editor.tools().newScript(isEmpty(in) ? kEmptyActor : templatesOf(playtest).actor));
    });
    ui.commands.add("setScript", [&](const json& in) {
        editor.tools().setScript(in.at("name").get<std::string>());
    });
    ui.commands.add("setScriptValue", [&](const json& in) {
        const json& value = in.at("value");
        editor.tools().setScriptValue(
            in.at("name").get<std::string>(),
            value.is_null() ? std::nullopt : std::optional(stagekit::readOptionValue(value)));
    });
    ui.commands.add("setLinks", [&](const json& in) {
        std::vector<ScriptLink> links;
        for (const json& link : in.at("links")) {
            links.push_back({link.at("name").get<std::string>(),
                             link.at("method").get<std::string>(),
                             link.at("target").get<ObjectId>()});
        }
        editor.tools().setLinks(in.at("id").get<ObjectId>(), std::move(links));
    });
    ui.commands.add("openScript", [&](const json& in) {
        const auto stage = in.at("stage").get<std::string>();
        openScript(
            ui, document, stage,
            stagekit::scriptFile(document.files().stage(stage), in.at("name").get<std::string>()));
    });
    ui.commands.add("stageScript", [&](const json& in) {
        openScript(ui, document, document.scene().stage(),
                   document.stageScript(isEmpty(in) ? kEmptyStage : templatesOf(playtest).stage));
    });
    ui.commands.add("actorScript", [&](const json& in) {
        openScript(ui, document, "",
                   document.actorScript(in.at("name").get<std::string>(),
                                        isEmpty(in) ? kEmptyActor : templatesOf(playtest).actor));
    });
    ui.commands.add("newUse", [&](const json& in) {
        openScript(
            ui, document, std::string(stagekit::kItemUses),
            document.itemUse(in.at("name").get<std::string>(), in.at("from").get<std::string>()));
    });
    ui.commands.add("editScript", [&](const json& in) {
        document.script().edit(in.at("text").get<std::string>());
    });
    ui.commands.add("askFlow", [&](const json& in) {
        ui.feed.send(flowMessage(in.at("text").get<std::string>()));
    });
    ui.commands.add("saveScript", [&](const json&) {
        document.script().save();
        document.files().scan();
    });
    ui.commands.add("closeScript", [&](const json&) { document.script().close(); });
    ui.commands.add("openScriptOutside", [&](const json&) {
        if (const auto& script = document.script().script()) {
            document.script().save();
            openFile(script->file);
        }
    });
    ui.feed.watch([&] { return document.script().revision(); },
                  [&] { return scriptMessage(document.script()); });
}

void addScriptCheck(const UiPorts& ui, ScriptCheck& check) {
    ui.commands.add("askHints", [&](const json& in) {
        const auto line = in.at("line").get<unsigned>();
        const auto column = in.at("column").get<unsigned>();
        json hints = json::array();
        for (const auto& [name, detail] : check.hints({line, column})) {
            hints.push_back({{"name", name}, {"detail", detail}});
        }
        ui.feed.send({{"type", "scriptHints"}, {"hints", std::move(hints)}});
    });
    ui.feed.always([&] { check.update(); });
    ui.feed.watch([&] {
        json problems = json::array();
        for (const auto& [line, text] : check.problems()) {
            problems.push_back({{"line", line}, {"text", text}});
        }
        return json{{"type", "scriptProblems"}, {"problems", std::move(problems)}};
    });
}

void addShaders(const UiPorts& ui, Editor& editor) {
    Document& document = editor.document();
    ProjectFiles& files = document.files();
    ui.commands.add("newShader", [&](const json& in) {
        openShader(ui, document,
                   createShader(files.root(), in.at("title").get<std::string>(),
                                in.at("text").get<std::string>()));
    });
    ui.commands.add("newEffect", [&](const json& in) {
        openShader(ui, document,
                   createEffect(files.root(), in.at("material").get<std::string>(),
                                in.at("text").get<std::string>()));
    });
    ui.commands.add("openShader", [&](const json& in) {
        openShader(ui, document, findShader(files.root(), in.at("name").get<std::string>()));
    });
    ui.commands.add("turnShader", [&](const json& in) {
        const Shader shader = findShader(files.root(), in.at("name").get<std::string>());
        ScriptEditor& code = document.script();
        if (code.script() && code.script()->file == shader.file) {
            code.save();
            code.close();
        }
        turnShader(shader, in.at("on").get<bool>());
        files.scan();
    });
}

}  // namespace stageforge
