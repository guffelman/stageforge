#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>

#include "assets/loader.hpp"
#include "project/writer.hpp"

namespace stageforge {

class ModelEditor {
public:
    ModelEditor(Loader& loader, std::filesystem::path previews)
        : loader_(loader), previews_(std::move(previews)) {}

    void setProject(const std::filesystem::path& root, ModelEdits edits);
    void save();
    void watch();

    void open(const GameFile& file);
    void close();
    void show(ModelOpened& opened);
    void setBuilt(EditedFile& edited);
    void noteMade(const EditsMade& made) { made_ = made.request; }
    void useSource(const SourceMade& made);

    [[nodiscard]] std::optional<std::filesystem::path> edit();
    [[nodiscard]] std::optional<std::filesystem::path> editPicture(const std::string& name);
    void load(const std::filesystem::path& file);
    void loadPicture(const std::string& name, const std::filesystem::path& file);
    void setMaterial(const std::string& name, const MaterialEdit& material);
    void restore();
    void setEdits(ModelEdits edits);
    void restorePicture(const std::string& name);
    void restoreMaterial(const std::string& name);
    void setPaint(SharedPaint paint);

    [[nodiscard]] const std::filesystem::path& root() const { return root_; }
    [[nodiscard]] bool isOpen() const { return open_; }
    [[nodiscard]] const ModelDetails* details() const { return details_ ? &*details_ : nullptr; }
    [[nodiscard]] const ModelEdit& current() const;
    [[nodiscard]] const ModelEdits& edits() const { return edits_; }
    [[nodiscard]] bool unsaved() const { return saved_ != edits_; }
    [[nodiscard]] Writer writer() const;
    [[nodiscard]] bool ready() const;
    void requireBuilt() const;
    [[nodiscard]] std::map<std::string, stagekit::Bytes> files() const;
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    [[nodiscard]] const GameFile& opened() const;
    [[nodiscard]] std::string folderOf(const GameFile& file) const;
    void change(const GameFile& file, const std::function<void(ModelEdit&)>& change);
    void send();

    Loader& loader_;
    std::filesystem::path previews_;
    std::filesystem::path root_;
    ModelEdits edits_;
    ModelEdits saved_;
    std::map<GameFile, std::optional<stagekit::Bytes>> built_;
    std::map<GameFile, std::vector<stagekit::FileTime>> watched_;
    std::optional<ModelDetails> details_;
    bool open_ = false;
    unsigned revision_ = 0;
    unsigned request_ = 0;
    unsigned made_ = 0;
};

}  // namespace stageforge
