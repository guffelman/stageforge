#include "editor/move_table.hpp"

#include <deque>
#include <set>

#include "editor/creature_checks.hpp"
#include "stagekit/framework/script_modules.hpp"
#include "stagekit/project/scripts.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

bool isInside(const fs::path& file, const fs::path& folder) {
    const fs::path relative = file.lexically_normal().lexically_relative(folder.lexically_normal());
    return !relative.empty() && *relative.begin() != "..";
}

}  // namespace

void MoveTable::open(ObjectId id) {
    if (id_ == id) {
        return;
    }
    close();
    id_ = id;
    watch();
}

void MoveTable::close() {
    id_.reset();
    model_.clear();
    changed_ = {};
    script_.clear();
    creature_.reset();
    moves_ = {};
    sounds_.clear();
    problem_.clear();
    ++revision_;
}

void MoveTable::watch() {
    const Object* const now = object();
    if (now == nullptr) {
        if (id_) {
            close();
        }
        return;
    }
    const fs::path model = document_.folder() / now->model;
    const stagekit::FileTime changed = stagekit::fileTime(model);
    if (model != model_ || changed != changed_) {
        model_ = model;
        changed_ = changed;
        loader_.readCreature(model);
    }
    const unsigned files = document_.files().revision();
    if (now->script != script_ || now->scriptValues != values_ || files != files_) {
        script_ = now->script;
        values_ = now->scriptValues;
        files_ = files;
        readMoves();
    }
}

void MoveTable::receive(const CreatureRead& read) {
    if (read.file == model_) {
        creature_ = read.creature;
        ++revision_;
    }
}

void MoveTable::readMoves() {
    problem_.clear();
    ++revision_;
    try {
        moves_ =
            creatureMoves(document_.folder(), document_.files().extensions(), script_, values_);
        sounds_ = creatureSounds(document_.folder(), document_.files().extensions(), script_);
    } catch (const std::exception& error) {
        moves_ = {};
        sounds_.clear();
        problem_ = error.what();
    }
}

fs::path MoveTable::fileWith(const Holds& holds, std::string_view what) const {
    const fs::path root = document_.project().root();
    std::deque<fs::path> waiting{
        document_.files().extensions().script(document_.folder(), script_)};
    std::set<fs::path> seen;
    fs::path shared;
    while (!waiting.empty()) {
        const fs::path file = waiting.front();
        waiting.pop_front();
        if (!seen.insert(file).second || !fs::is_regular_file(file)) {
            continue;
        }
        const std::string text = stagekit::readText(file);
        if (holds(text)) {
            if (isInside(file, root)) {
                return file;
            }
            shared = file;
        }
        for (const std::string& name : stagekit::sharedModules(text)) {
            waiting.push_back(
                document_.files().extensions().script(root / stagekit::kPlugins, name));
        }
    }
    if (!shared.empty()) {
        stagekit::fail("{} is part of stagekit, so change it in a script of your own",
                       shared.filename().string());
    }
    stagekit::fail("the scripts of this creature do not say where {} is", what);
}

void MoveTable::edit(const std::vector<MoveEdit>& edits) {
    const std::string& move = edits.front().field.move;
    const fs::path file = fileWith(
        [&](std::string_view script) {
            return stagekit::moveNumber(script, {move, 0, "from"}).has_value();
        },
        move);
    std::string text = stagekit::readText(file);
    for (const auto& [field, value] : edits) {
        text = stagekit::setMoveNumber(text, field, value);
    }
    changeScript("a move", file, std::move(text));
}

void MoveTable::setSounds(const stagekit::SoundMoment& moment) {
    const fs::path file = fileWith(
        [&](std::string_view script) { return stagekit::hasSounds(script, moment.isVoice); },
        moment.isVoice ? "the list called voice" : "the list called sounds");
    changeScript("the sounds of a creature", file,
                 stagekit::setSounds(stagekit::readText(file), moment));
}

void MoveTable::changeScript(std::string title, const fs::path& file, std::string text) {
    document_.changeScript(std::move(title), file, std::move(text));
    readMoves();
}

const Object* MoveTable::object() const {
    const Object* const found = id_ ? document_.scene().find(*id_) : nullptr;
    return found != nullptr && found->isCreature() ? found : nullptr;
}

}  // namespace stageforge
