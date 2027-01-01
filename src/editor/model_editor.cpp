#include "editor/model_editor.hpp"

#include <algorithm>
#include <format>
#include <string_view>

#include "assets/asset_copy.hpp"
#include "project/project_files.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/project_paths.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

std::string safeName(std::string name) {
    std::ranges::replace_if(
        name,
        [](char c) {
            const bool digit = c >= '0' && c <= '9';
            const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
            return !digit && !letter;
        },
        '_');
    return name;
}

}  // namespace

void ModelEditor::setProject(const fs::path& root, ModelEdits edits) {
    root_ = root;
    built_.clear();
    loader_.setEdits(root_, {}, ++request_);
    edits_ = std::move(edits);
    saved_ = edits_;
    close();
    send();
}

void ModelEditor::save() {
    if (unsaved()) {
        writer()(root_);
        saved_ = edits_;
    }
}

Writer ModelEditor::writer() const {
    return [edits = edits_](const fs::path& root) { writeModelEdits(root / kModelEdits, edits); };
}

void ModelEditor::send() {
    watched_.clear();
    for (const auto& [model, edit] : edits_) {
        watched_[model] = fileTimes(root_, edit);
    }
    loader_.setEdits(root_, edits_, ++request_);
    ++revision_;
}

void ModelEditor::watch() {
    const bool changed = std::ranges::any_of(watched_, [&](const auto& entry) {
        return fileTimes(root_, edits_.at(entry.first)) != entry.second;
    });
    if (changed) {
        send();
    }
}

void ModelEditor::open(const GameFile& file) {
    loader_.openModel(file, previews_);
    details_.reset();
    open_ = true;
    ++revision_;
}

void ModelEditor::close() {
    details_.reset();
    open_ = false;
    ++revision_;
}

void ModelEditor::show(ModelOpened& opened) {
    if (open_) {
        details_ = std::move(opened.details);
        ++revision_;
    }
}

void ModelEditor::setBuilt(EditedFile& edited) {
    if (edits_.contains(edited.file)) {
        built_[edited.file] = std::move(edited.data);
    } else {
        built_.erase(edited.file);
    }
    ++revision_;
}

const GameFile& ModelEditor::opened() const {
    if (!details_) {
        stagekit::fail("open a model first");
    }
    return details_->file;
}

const ModelEdit& ModelEditor::current() const {
    static const ModelEdit kNone;
    const auto found = details_ ? edits_.find(details_->file) : edits_.end();
    return found != edits_.end() ? found->second : kNone;
}

void ModelEditor::change(const GameFile& model, const std::function<void(ModelEdit&)>& change) {
    ModelEdit edit = edits_[model];
    change(edit);
    if (edit.empty()) {
        edits_.erase(model);
        built_.erase(model);
    } else {
        edits_[model] = std::move(edit);
    }
    send();
}

void ModelEditor::setEdits(ModelEdits edits) {
    edits_ = std::move(edits);
    std::erase_if(built_, [&](const auto& entry) { return !edits_.contains(entry.first); });
    send();
}

std::string ModelEditor::folderOf(const GameFile& model) const {
    const fs::path archive(model.archive);
    std::string holder = safeName(archive.stem().string());
    if (model.archive.starts_with("/res/Stage/")) {
        holder = safeName(archive.parent_path().filename().string()) + "_" + holder;
    }
    return std::format("models/{}/{}", holder, safeName(stemOf(model)));
}

void ModelEditor::useSource(const SourceMade& made) {
    change(made.file, [&](ModelEdit& edit) {
        (made.picture.empty() ? edit.source : edit.pictures[made.picture]) = made.source;
    });
}

std::optional<fs::path> ModelEditor::edit() {
    const GameFile& model = opened();
    if (isPicture(model)) {
        return editPicture(details_->pictures.front().name);
    }
    if (const std::string& source = current().source; source.ends_with(".blend")) {
        return root_ / source;
    }
    const std::string source = std::format("{}/{}.blend", folderOf(model), safeName(stemOf(model)));
    if (!fs::exists(root_ / source)) {
        loader_.ask("models of the game",
                    [model, source, file = root_ / source](const GameWork& work) {
                        writeModelBlend(work.game, model, file);
                        work.send(SourceMade{model, {}, source, file});
                    });
        return std::nullopt;
    }
    useSource({model, {}, source, root_ / source});
    return root_ / source;
}

std::optional<fs::path> ModelEditor::editPicture(const std::string& name) {
    const GameFile& model = opened();
    const auto& pictures = current().pictures;
    if (const auto found = pictures.find(name); found != pictures.end()) {
        return root_ / found->second;
    }
    const std::string source = std::format("{}/{}.png", folderOf(model), safeName(name));
    if (!fs::exists(root_ / source)) {
        loader_.ask("pictures of the game",
                    [model, name, source, file = root_ / source](const GameWork& work) {
                        writePicture(work.game, model, name, file);
                        work.send(SourceMade{model, name, source, file});
                    });
        return std::nullopt;
    }
    useSource({model, name, source, root_ / source});
    return root_ / source;
}

void ModelEditor::load(const fs::path& from) {
    if (isPicture(opened())) {
        loadPicture(details_->pictures.front().name, from);
        return;
    }
    if (kindOfFile(from) != AssetKind::Model && stagekit::lowerExtension(from) != ".bmd") {
        stagekit::fail("{} is not a model stageforge can read", from.filename().string());
    }
    useSource(
        {opened(),
         {},
         copyIn(root_, std::format("{}/{}", folderOf(opened()), safeName(from.stem().string())),
                from),
         {}});
}

void ModelEditor::loadPicture(const std::string& name, const fs::path& from) {
    useSource({opened(),
               name,
               copyIn(root_, std::format("{}/{}", folderOf(opened()), safeName(name)), from),
               {}});
}

void ModelEditor::setMaterial(const std::string& name, const MaterialEdit& material) {
    change(opened(), [&](ModelEdit& edit) { edit.materials[name] = material; });
}

void ModelEditor::restore() {
    change(opened(), [](ModelEdit& edit) { edit = {}; });
}

void ModelEditor::restorePicture(const std::string& name) {
    change(opened(), [&](ModelEdit& edit) { edit.pictures.erase(name); });
}

void ModelEditor::restoreMaterial(const std::string& name) {
    change(opened(), [&](ModelEdit& edit) { edit.materials.erase(name); });
}

void ModelEditor::setPaint(SharedPaint paint) {
    change(opened(), [&](ModelEdit& edit) { edit.paint = std::move(paint); });
}

bool ModelEditor::ready() const {
    return edits_.empty() ||
           (made_ == request_ && std::ranges::all_of(edits_, [&](const auto& entry) {
                return built_.contains(entry.first);
            }));
}

void ModelEditor::requireBuilt() const {
    for (const auto& [model, edit] : edits_) {
        const auto found = built_.find(model);
        if (made_ != request_ || found == built_.end() || !found->second) {
            loader_.failUnbuilt("model " + stemOf(model));
        }
    }
}

std::map<std::string, stagekit::Bytes> ModelEditor::files() const {
    std::map<std::string, stagekit::Bytes> out;
    for (const auto& [model, data] : built_) {
        if (data) {
            out[model.path().substr(1)] = *data;
        }
    }
    return out;
}

}  // namespace stageforge
