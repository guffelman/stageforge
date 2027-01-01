#include "project/script_editor.hpp"

#include <nlohmann/json.hpp>
#include <utility>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "utility/hash.hpp"

namespace stageforge {

using nlohmann::json;

void ScriptEditor::open(OpenScript script) {
    if (script_ && script_->file == script.file) {
        return;
    }
    if (unsaved()) {
        save();
    }
    script_ = std::move(script);
    read();
}

void ScriptEditor::close() {
    script_.reset();
    ++revision_;
    ++edits_;
}

void ScriptEditor::edit(std::string text) {
    if (script_) {
        script_->text = std::move(text);
        ++edits_;
    }
}

void ScriptEditor::save() {
    if (!unsaved()) {
        return;
    }
    if (stagekit::fileTime(script_->file) != script_->changed) {
        stagekit::fail("{} was changed by another program too. Close it here to keep that version",
                       script_->file.filename().string());
    }
    stagekit::replaceText(script_->file, script_->text);
    script_->saved = script_->text;
    script_->changed = stagekit::fileTime(script_->file);
}

void ScriptEditor::watch() {
    if (!script_ || unsaved()) {
        return;
    }
    const stagekit::FileTime now = stagekit::fileTime(script_->file);
    if (!now) {
        close();
    } else if (now != script_->changed) {
        read();
    }
}

FileState ScriptEditor::savedState() const {
    return script_->changed ? FileState(Hash().add(script_->saved).value()) : std::nullopt;
}

Writer ScriptEditor::writer(const std::filesystem::path& project) const {
    return [script = *script_, file = script_->file.lexically_relative(project).generic_string()](
               const std::filesystem::path& folder) {
        stagekit::replaceText(folder / kKeptScript,
                              json{{"shader", script.kind == CodeKind::Shader},
                                   {"stage", script.stage},
                                   {"name", script.name},
                                   {"file", file}}
                                  .dump(2));
        stagekit::replaceText(stagekit::safePath(folder, file), script.text);
    };
}

void ScriptEditor::takeBack(const std::filesystem::path& folder,
                            const std::filesystem::path& project) {
    const json kept = json::parse(stagekit::readText(folder / kKeptScript));
    const auto file = kept.at("file").get<std::string>();
    std::string text = stagekit::readText(stagekit::safePath(folder, file));
    OpenScript script{.kind = kept.at("shader").get<bool>() ? CodeKind::Shader : CodeKind::Script,
                      .stage = kept.at("stage").get<std::string>(),
                      .name = kept.at("name").get<std::string>(),
                      .file = stagekit::safePath(project, file)};
    if (std::filesystem::exists(script.file)) {
        open(std::move(script));
    } else {
        script_ = std::move(script);
    }
    script_->text = std::move(text);
    ++revision_;
    ++edits_;
}

void ScriptEditor::read() {
    script_->saved = stagekit::readText(script_->file);
    script_->text = script_->saved;
    script_->changed = stagekit::fileTime(script_->file);
    ++revision_;
    ++edits_;
}

}  // namespace stageforge
