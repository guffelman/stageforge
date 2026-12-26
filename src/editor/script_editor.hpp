#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "stagekit/utility/file_time.hpp"

namespace stageforge {

enum class CodeKind { Script, Shader };

struct OpenScript {
    CodeKind kind = CodeKind::Script;
    std::string stage;
    std::string name;
    std::filesystem::path file;
    std::string saved;
    std::string text;
    stagekit::FileTime changed;
};

class ScriptEditor {
public:
    void open(OpenScript script);
    void close();
    void edit(std::string text);
    void save();
    void watch();

    [[nodiscard]] const std::optional<OpenScript>& script() const { return script_; }
    [[nodiscard]] bool unsaved() const { return script_ && script_->text != script_->saved; }
    [[nodiscard]] unsigned revision() const { return revision_; }
    [[nodiscard]] unsigned edits() const { return edits_; }

private:
    void read();

    std::optional<OpenScript> script_;
    unsigned revision_ = 0;
    unsigned edits_ = 0;
};

}  // namespace stageforge
