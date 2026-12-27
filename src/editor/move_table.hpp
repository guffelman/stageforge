#pragma once

#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "assets/loader.hpp"
#include "courage/mod/creature_moves.hpp"
#include "courage/mod/creature_sounds.hpp"
#include "editor/document.hpp"
#include "stagekit/import/creature.hpp"
#include "stagekit/import/file_time.hpp"

namespace stageforge {

struct MoveEdit {
    stagekit::MoveField field;
    double value = 0;
};

class MoveTable {
public:
    MoveTable(Document& document, Loader& loader) : document_(document), loader_(loader) {}

    void open(ObjectId id);
    void close();
    void watch();
    void receive(const CreatureRead& read);
    void edit(const std::vector<MoveEdit>& edits);
    void setSounds(const stagekit::SoundMoment& moment);

    [[nodiscard]] const Object* object() const;
    [[nodiscard]] const std::shared_ptr<const stagekit::Creature>& creature() const {
        return creature_;
    }
    [[nodiscard]] std::string key() const { return creatureKey(model_); }
    [[nodiscard]] const stagekit::CreatureMoves& moves() const { return moves_; }
    [[nodiscard]] const std::vector<stagekit::SoundMoment>& sounds() const { return sounds_; }
    [[nodiscard]] const std::string& problem() const { return problem_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    void readMoves();
    using Holds = std::function<bool(std::string_view script)>;
    [[nodiscard]] std::filesystem::path fileWith(const Holds& holds, std::string_view what) const;
    void changeScript(std::string title, const std::filesystem::path& file, std::string text);

    Document& document_;
    Loader& loader_;
    std::optional<ObjectId> id_;
    std::filesystem::path model_;
    stagekit::FileTime changed_;
    std::string script_;
    stagekit::ScriptValues values_;
    std::shared_ptr<const stagekit::Creature> creature_;
    stagekit::CreatureMoves moves_;
    std::vector<stagekit::SoundMoment> sounds_;
    std::string problem_;
    unsigned files_ = 0;
    unsigned revision_ = 0;
};

}  // namespace stageforge
