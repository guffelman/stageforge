#pragma once

#include <filesystem>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "assets/loader.hpp"
#include "courage/stage/talk.hpp"
#include "project/project_part.hpp"
#include "project/writer.hpp"

namespace stageforge {

[[nodiscard]] const ProjectPart& talksPart();
[[nodiscard]] nlohmann::json readTalkList(const std::filesystem::path& root);

class TalkEditor {
public:
    explicit TalkEditor(Loader& loader) : loader_(loader) {}

    void setProject(const std::filesystem::path& root, nlohmann::json talks);
    void setGameStages(std::vector<std::string> stages);
    void setLines(std::vector<stagekit::SpokenLine> lines);
    void save();
    void show(TalksMade& made);
    void makeAgain() { make(); }

    void edit(const nlohmann::json& talk);
    void remove(unsigned number);
    void setTalks(nlohmann::json talks);

    [[nodiscard]] const nlohmann::json& talks() const { return talks_; }
    [[nodiscard]] const std::string& problem() const { return problem_; }
    [[nodiscard]] bool unsaved() const { return saved_ != talks_; }
    [[nodiscard]] Writer writer() const;
    [[nodiscard]] bool ready() const { return made_ == request_; }
    void requireBuilt() const;
    [[nodiscard]] stagekit::TalkFiles files() const;
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    void make();

    Loader& loader_;
    std::filesystem::path root_;
    nlohmann::json talks_ = nlohmann::json::array();
    nlohmann::json saved_ = nlohmann::json::array();
    std::vector<std::string> gameStages_;
    std::vector<stagekit::SpokenLine> lines_;
    stagekit::TalkFiles own_;
    stagekit::TalkFiles game_;
    std::string problem_;
    unsigned request_ = 0;
    unsigned made_ = 0;
    unsigned revision_ = 0;
};

}  // namespace stageforge
