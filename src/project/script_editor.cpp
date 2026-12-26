#include "project/script_editor.hpp"

#include <utility>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {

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

void ScriptEditor::read() {
    script_->saved = stagekit::readText(script_->file);
    script_->text = script_->saved;
    script_->changed = stagekit::fileTime(script_->file);
    ++revision_;
    ++edits_;
}

}  // namespace stageforge
