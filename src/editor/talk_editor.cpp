#include "editor/talk_editor.hpp"

#include <algorithm>
#include <utility>

#include "stagekit/utility/error.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

auto findTalk(json& talks, unsigned number) {
    return std::ranges::find(talks, number,
                             [](const json& talk) { return talk.at("number").get<unsigned>(); });
}

void renameJumps(json& in, const std::string& before, const std::string& after) {
    if (in.is_object() && in.value("kind", "") == "go" && in.at("name") == before) {
        in["name"] = after;
    }
    if (in.is_structured()) {
        for (json& part : in) {
            renameJumps(part, before, after);
        }
    }
}

}  // namespace

const ProjectPart& talksPart() {
    static const ProjectPart talks{"talks", json::array(),
                                   [](const json& held) { (void)stagekit::readTalks(held.dump()); },
                                   [](const json& held) { return held.empty(); }};
    return talks;
}

json readTalkList(const std::filesystem::path& root) { return readPart(talksPart(), root); }

void TalkEditor::setProject(const std::filesystem::path& root, json talks) {
    root_ = root;
    talks_ = std::move(talks);
    saved_ = talks_;
    gameStages_.clear();
    make();
}

void TalkEditor::setGameStages(std::vector<std::string> stages) {
    if (stages != gameStages_) {
        gameStages_ = std::move(stages);
        make();
    }
}

void TalkEditor::setLines(std::vector<stagekit::SpokenLine> lines) {
    if (lines != lines_) {
        lines_ = std::move(lines);
        make();
    }
}

void TalkEditor::save() {
    if (unsaved()) {
        writer()(root_);
        saved_ = talks_;
    }
}

Writer TalkEditor::writer() const {
    return [talks = talks_](const std::filesystem::path& root) {
        writePart(talksPart(), root, talks);
    };
}

void TalkEditor::edit(const json& talk) {
    (void)stagekit::readTalks(json::array({talk}).dump());
    const auto found = findTalk(talks_, talk.at("number").get<unsigned>());
    if (found == talks_.end()) {
        talks_.push_back(talk);
    } else {
        const auto before = found->at("name").get<std::string>();
        *found = talk;
        renameJumps(talks_, before, talk.at("name").get<std::string>());
    }
    make();
}

void TalkEditor::remove(unsigned number) {
    if (const auto found = findTalk(talks_, number); found != talks_.end()) {
        talks_.erase(found);
        make();
    }
}

void TalkEditor::setTalks(json talks) {
    talks_ = std::move(talks);
    make();
}

void TalkEditor::make() {
    ++revision_;
    ++request_;
    made_ = request_;
    own_.clear();
    game_.clear();
    problem_.clear();
    if (talks_.empty() && lines_.empty()) {
        return;
    }
    stagekit::Spoken spoken{stagekit::readTalks(talks_.dump()), lines_};
    try {
        own_ = stagekit::ownTalkFiles(spoken);
    } catch (const stagekit::Error& error) {
        problem_ = error.what();
        return;
    }
    if (gameStages_.empty() || !loader_.hasGame()) {
        return;
    }
    made_ = request_ - 1;
    loader_.askForProject(
        "conversations of the game", [spoken = std::move(spoken), stages = gameStages_,
                                      request = request_](const GameWork& work) {
            work.announce(TalksMade{request, stagekit::gameTalkFiles(work.game, stages, spoken)});
        });
}

void TalkEditor::show(TalksMade& made) {
    if (made.request == request_) {
        game_ = std::move(made.files);
        made_ = request_;
    }
}

void TalkEditor::requireBuilt() const {
    if (!problem_.empty()) {
        stagekit::fail("{}", problem_);
    }
    if (!ready()) {
        loader_.failUnbuilt("conversations");
    }
}

stagekit::TalkFiles TalkEditor::files() const {
    stagekit::TalkFiles out = own_;
    out.insert(game_.begin(), game_.end());
    return out;
}

}  // namespace stageforge
