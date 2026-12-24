#include "ui/topics/topics.hpp"

#include "scene/scripts.hpp"
#include "scene/shaders.hpp"
#include "ui/open_file.hpp"

namespace stageforge {
namespace {

using nlohmann::json;
namespace fs = std::filesystem;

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

}  // namespace

void addScripts(const UiPorts& ui, Editor& editor, const Playtest& playtest) {
    Document& document = editor.document();
    ui.commands.add("newScript", [&](const json&) {
        openScript(ui, document, document.scene().stage(),
                   editor.tools().newScript(playtest.framework().templates().actor));
    });
    ui.commands.add("setScript", [&](const json& in) {
        editor.tools().setScript(in.at("name").get<std::string>());
    });
    ui.commands.add("openScript", [&](const json& in) {
        const auto stage = in.at("stage").get<std::string>();
        openScript(ui, document, stage,
                   scriptFile(document.files().stage(stage), in.at("name").get<std::string>()));
    });
    ui.commands.add("stageScript", [&](const json&) {
        openScript(ui, document, document.scene().stage(),
                   document.stageScript(playtest.framework().templates().stage));
    });
    ui.commands.add("actorScript", [&](const json& in) {
        openScript(ui, document, "",
                   document.actorScript(in.at("name").get<std::string>(),
                                        playtest.framework().templates().actor));
    });
    ui.commands.add("editScript", [&](const json& in) {
        document.script().edit(in.at("text").get<std::string>());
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

void addShaders(const UiPorts& ui, Editor& editor) {
    Document& document = editor.document();
    ProjectFiles& files = document.files();
    ui.commands.add("newShader", [&](const json& in) {
        openShader(ui, document,
                   createShader(files.root(), in.at("title").get<std::string>(),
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
