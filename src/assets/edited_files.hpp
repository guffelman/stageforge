#pragma once

#include <filesystem>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "scene/model_edit.hpp"
#include "stagekit/game/game_data.hpp"
#include "utility/file_time.hpp"

namespace stageforge {

struct EditedFile {
    GameFile file;
    // Nothing when the file is the game's own again.
    std::optional<stagekit::Bytes> data;
};

class EditedFiles {
public:
    using Report = std::function<void(const std::string&)>;

    void set(std::filesystem::path root, ModelEdits edits);
    [[nodiscard]] std::vector<EditedFile> apply(stagekit::GameData& game, const Report& report);

private:
    struct Wanted {
        std::filesystem::path root;
        ModelEdits edits;
    };
    struct Applied {
        ModelEdit edit;
        std::vector<FileTime> times;
        bool operator==(const Applied&) const = default;
    };

    [[nodiscard]] std::optional<Wanted> take();

    std::mutex mutex_;
    std::optional<Wanted> wanted_;
    std::filesystem::path root_;
    std::map<GameFile, Applied> applied_;
};

[[nodiscard]] std::vector<FileTime> fileTimes(const std::filesystem::path& root,
                                              const ModelEdit& edit);

}  // namespace stageforge
