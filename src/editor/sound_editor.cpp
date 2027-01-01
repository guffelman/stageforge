#include "editor/sound_editor.hpp"

#include <algorithm>
#include <format>
#include <utility>
#include <vector>

#include "assets/asset_copy.hpp"
#include "project/project_files.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/project_paths.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kFolder = "sounds";
constexpr std::string_view kUnnamed = "sound";

}  // namespace

void SoundEditor::setProject(const fs::path& root, SoundEdits edits) {
    root_ = root;
    built_.clear();
    watched_.clear();
    edits_ = std::move(edits);
    saved_ = edits_;
    close();
    for (const auto& [name, edit] : edits_) {
        if (loader_.hasGame() || !isMusic(name)) {
            make(name);
        }
    }
}

void SoundEditor::makeAgain() {
    for (const auto& [name, edit] : edits_) {
        if (isMusic(name)) {
            make(name);
        }
    }
    if (isOpen() && isMusic(opened_)) {
        make(opened_);
    }
}

void SoundEditor::save() {
    if (unsaved()) {
        writer()(root_);
        saved_ = edits_;
    }
}

Writer SoundEditor::writer() const {
    return [edits = edits_](const fs::path& root) { writeSoundEdits(root / kSoundEdits, edits); };
}

void SoundEditor::watch() {
    std::vector<std::string> changed;
    for (const auto& [name, time] : watched_) {
        if (stagekit::fileTime(root_ / edits_.at(name).source) != time) {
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
    loader_.makeSound(name, edit, root_);
    watched_.erase(name);
    if (edit && !edit->source.empty()) {
        watched_[name] = stagekit::fileTime(root_ / edit->source);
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

std::set<std::string> SoundEditor::ownNames() const {
    std::set<std::string> out;
    for (const auto& [name, edit] : edits_) {
        if (name.starts_with(kOwnSounds)) {
            out.insert(name.substr(kOwnSounds.size()));
        }
    }
    return out;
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
    const SoundEdit before = current();
    change(opened_,
           {.source = keep(opened_, from), .volume = before.volume, .loops = before.loops});
}

void SoundEditor::add(const fs::path& from) {
    const std::string plain = stagekit::plainName(from.stem().string(), kUnnamed);
    std::string name = std::format("{}{}", kOwnSounds, plain);
    for (int next = 2; edits_.contains(name); ++next) {
        name = std::format("{}{}_{}", kOwnSounds, plain, next);
    }
    change(name, {.source = keep(name, from)});
    open(name);
}

void SoundEditor::adopt(const std::string& name, SoundEdit edit, const fs::path& from) {
    edit.source = keep(name, from);
    change(name, edit);
}

std::string SoundEditor::keep(const std::string& name, const fs::path& from) const {
    if (kindOfFile(from) != AssetKind::Sound) {
        stagekit::fail("{} is not a .wav, .mp3 or .flac file", from.filename().string());
    }
    return copyIn(root_, std::format("{}/{}/{}", kFolder, name, from.stem().string()), from);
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
    if (!isMusic(opened_)) {
        stagekit::fail("load a sound file first");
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
    if (opened_.starts_with(kOwnSounds)) {
        close();
        return;
    }
    make(opened_);
    ++revision_;
}

void SoundEditor::setEdits(SoundEdits edits) {
    const SoundEdits before = std::exchange(edits_, std::move(edits));
    std::erase_if(built_, [&](const auto& entry) {
        const auto old = before.find(entry.first);
        return old == before.end() || editFor(entry.first) != old->second;
    });
    std::erase_if(watched_, [&](const auto& entry) { return !edits_.contains(entry.first); });
    for (const auto& [name, edit] : edits_) {
        if (!built_.contains(name)) {
            make(name);
        }
    }
    if (opened_.starts_with(kOwnSounds) && !edits_.contains(opened_)) {
        close();
    } else if (isOpen()) {
        make(opened_);
    }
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

void SoundEditor::addTo(stagekit::Mod& mod) const {
    for (const auto& [name, data] : built_) {
        if (!data) {
            continue;
        }
        if (const auto number = gameSoundOf(name)) {
            mod.gameSounds[*number] = *data;
        } else if (isMusic(name)) {
            mod.sounds[musicPath(name).substr(1)] = *data;
        } else {
            mod.ownSounds[name.substr(kOwnSounds.size())] = *data;
        }
    }
}

}  // namespace stageforge
