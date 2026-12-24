#include "editor/sound_editor.hpp"

#include <algorithm>
#include <format>
#include <utility>
#include <vector>

#include "editor/asset_copy.hpp"
#include "editor/project_files.hpp"
#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kFolder = "sounds";

}  // namespace

void SoundEditor::setProject(const fs::path& root, SoundEdits edits) {
    root_ = root;
    built_.clear();
    watched_.clear();
    edits_ = std::move(edits);
    saved_ = edits_;
    close();
    if (loader_.hasGame()) {
        for (const auto& [name, edit] : edits_) {
            make(name);
        }
    }
}

void SoundEditor::save() {
    if (unsaved()) {
        writeSoundEdits(root_ / kSoundEdits, edits_);
        saved_ = edits_;
    }
}

void SoundEditor::watch() {
    std::vector<std::string> changed;
    for (const auto& [name, time] : watched_) {
        if (fileTime(root_ / edits_.at(name).source) != time) {
            changed.push_back(name);
        }
    }
    std::ranges::for_each(changed, [this](const std::string& name) { make(name); });
}

void SoundEditor::open(const std::string& name) {
    make(name);
    opened_ = name;
    shown_.reset();
    ++revision_;
}

void SoundEditor::close() {
    opened_.clear();
    shown_.reset();
    ++revision_;
}

void SoundEditor::make(const std::string& name) {
    const std::optional<SoundEdit> edit = editFor(name);
    loader_.askForProject("sounds of the game", [name, edit, root = root_](const GameWork& work) {
        work.announce(makeSound(work.game.disc(), name, edit, root));
    });
    watched_.erase(name);
    if (edit && !edit->source.empty()) {
        watched_[name] = fileTime(root_ / edit->source);
    }
}

void SoundEditor::show(SoundMade& made) {
    if (made.project != root_ || made.edit != editFor(made.name)) {
        return;
    }
    if (made.edit && made.problem.empty()) {
        built_[made.name] = std::move(made.file);
    } else if (made.edit) {
        built_[made.name] = std::nullopt;
    }
    if (made.name == opened_) {
        shown_ = std::move(made);
    }
    ++revision_;
}

std::optional<SoundEdit> SoundEditor::editFor(const std::string& name) const {
    const auto found = edits_.find(name);
    return found != edits_.end() ? std::optional(found->second) : std::nullopt;
}

SoundEdit SoundEditor::current() const {
    return editFor(opened_).value_or(shown_ ? shown_->usual : SoundEdit());
}

void SoundEditor::requireShown() const {
    if (!shown_) {
        stagekit::fail("open a sound first");
    }
}

void SoundEditor::change(const std::string& name, const SoundEdit& edit) {
    edits_[name] = edit;
    built_.erase(name);
    make(name);
    ++revision_;
}

void SoundEditor::setEdit(const SoundEdit& edit) {
    requireShown();
    change(opened_, edit);
}

void SoundEditor::load(const fs::path& from) {
    requireShown();
    if (kindOfFile(from) != AssetKind::Sound) {
        stagekit::fail("{} is not a .wav, .mp3 or .flac file", from.filename().string());
    }
    const std::string source =
        copyIn(root_, std::format("{}/{}/{}", kFolder, opened_, from.stem().string()), from);
    const SoundEdit before = current();
    change(opened_, {.source = source, .volume = before.volume, .loops = before.loops});
}

void SoundEditor::useSource(const SoundCopied& copied) {
    if (copied.project != root_) {
        return;
    }
    SoundEdit edit = editFor(copied.name).value_or(copied.edit);
    edit.source = copied.edit.source;
    change(copied.name, edit);
}

std::optional<fs::path> SoundEditor::exportSource() {
    requireShown();
    SoundEdit edit = current();
    if (!edit.source.empty()) {
        return root_ / edit.source;
    }
    edit.source = std::format("{}/{}.wav", kFolder, opened_);
    if (fs::exists(root_ / edit.source)) {
        change(opened_, edit);
        return root_ / edit.source;
    }
    loader_.askForProject(
        "sounds of the game", [copied = SoundCopied{root_, opened_, edit}](const GameWork& work) {
            writeMusic(work.game.disc(), copied.name, copied.project / copied.edit.source);
            work.announce(copied);
        });
    return std::nullopt;
}

void SoundEditor::restore() {
    requireShown();
    edits_.erase(opened_);
    built_.erase(opened_);
    make(opened_);
    ++revision_;
}

bool SoundEditor::ready() const {
    return std::ranges::all_of(edits_,
                               [&](const auto& entry) { return built_.contains(entry.first); });
}

void SoundEditor::requireBuilt() const {
    for (const auto& [name, edit] : edits_) {
        const auto found = built_.find(name);
        if (found == built_.end() || !found->second) {
            loader_.failUnbuilt("sound " + name);
        }
    }
}

std::map<std::string, stagekit::Bytes> SoundEditor::files() const {
    std::map<std::string, stagekit::Bytes> out;
    for (const auto& [name, data] : built_) {
        if (data) {
            out[musicPath(name).substr(1)] = *data;
        }
    }
    return out;
}

}  // namespace stageforge
