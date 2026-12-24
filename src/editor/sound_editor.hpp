#pragma once

#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>

#include "assets/loader.hpp"
#include "utility/file_time.hpp"

namespace stageforge {

class SoundEditor {
public:
    explicit SoundEditor(Loader& loader) : loader_(loader) {}

    void setProject(const std::filesystem::path& root, SoundEdits edits);
    void save();
    void watch();

    void open(const std::string& name);
    void close();
    void show(SoundMade& made);
    void useSource(const SoundCopied& copied);

    void setEdit(const SoundEdit& edit);
    void load(const std::filesystem::path& from);
    [[nodiscard]] std::optional<std::filesystem::path> exportSource();
    void restore();

    [[nodiscard]] bool isOpen() const { return !opened_.empty(); }
    [[nodiscard]] const SoundMade* shown() const { return shown_ ? &*shown_ : nullptr; }
    [[nodiscard]] SoundEdit current() const;
    [[nodiscard]] const SoundEdits& edits() const { return edits_; }
    [[nodiscard]] bool unsaved() const { return saved_ != edits_; }
    [[nodiscard]] bool ready() const;
    void requireBuilt() const;
    [[nodiscard]] std::map<std::string, stagekit::Bytes> files() const;
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    [[nodiscard]] std::optional<SoundEdit> editFor(const std::string& name) const;
    void requireShown() const;
    void change(const std::string& name, const SoundEdit& edit);
    void make(const std::string& name);

    Loader& loader_;
    std::filesystem::path root_;
    SoundEdits edits_;
    SoundEdits saved_;
    std::map<std::string, std::optional<stagekit::Bytes>> built_;
    std::map<std::string, FileTime> watched_;
    std::string opened_;
    std::optional<SoundMade> shown_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
