#pragma once

#include <filesystem>
#include <functional>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "courage/game/game_data.hpp"
#include "scene/model_edit.hpp"
#include "stagekit/import/file_time.hpp"

namespace stageforge {

struct EditedFile {
    GameFile file;
    std::optional<stagekit::Bytes> data;
};

struct EditsMade {
    unsigned request = 0;
};

struct EditedFilesMade {
    std::vector<EditedFile> files;
    std::optional<EditsMade> made;
};

class EditedFiles {
public:
    using Report = std::function<void(const std::string&)>;

    void set(std::filesystem::path root, ModelEdits edits, unsigned request);
    void startAgain();
    [[nodiscard]] EditedFilesMade apply(stagekit::GameData& game, const Report& report);

private:
    struct Wanted {
        std::filesystem::path root;
        ModelEdits edits;
        std::set<GameFile> dropped;
        unsigned request = 0;
    };
    struct Applied {
        ModelEdit edit;
        std::vector<stagekit::FileTime> times;
        bool operator==(const Applied&) const = default;
    };

    [[nodiscard]] std::optional<Wanted> take();

    std::mutex mutex_;
    std::optional<Wanted> wanted_;
    std::set<GameFile> asked_;
    std::filesystem::path root_;
    std::map<GameFile, Applied> applied_;
    unsigned request_ = 0;
};

[[nodiscard]] std::vector<stagekit::FileTime> fileTimes(const std::filesystem::path& root,
                                                        const ModelEdit& edit);

}  // namespace stageforge
