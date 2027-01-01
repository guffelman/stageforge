#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

#include "project/file_states.hpp"
#include "project/writer.hpp"
#include "stagekit/import/file_time.hpp"

namespace stageforge {

inline constexpr std::string_view kKeptScript = "script.json";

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
    void takeBack(const std::filesystem::path& folder, const std::filesystem::path& project);

    [[nodiscard]] const std::optional<OpenScript>& script() const { return script_; }
    [[nodiscard]] bool unsaved() const {
        return script_ && (!script_->changed || script_->text != script_->saved);
    }
    [[nodiscard]] FileState savedState() const;
    [[nodiscard]] Writer writer(const std::filesystem::path& project) const;
    [[nodiscard]] unsigned revision() const { return revision_; }
    [[nodiscard]] unsigned edits() const { return edits_; }

private:
    void read();

    std::optional<OpenScript> script_;
    unsigned revision_ = 0;
    unsigned edits_ = 0;
};

}  // namespace stageforge
