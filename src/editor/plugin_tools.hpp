#pragma once

#include <string>
#include <vector>

#include "editor/document.hpp"
#include "editor/selection.hpp"
#include "stagekit/framework/script_info.hpp"

namespace stageforge {

struct PluginTool {
    std::string plugin;
    std::string name;
    std::vector<stagekit::ScriptProperty> properties;
};

class PluginTools {
public:
    PluginTools(Document& document, Selection& selection)
        : document_(document), selection_(selection) {}

    void run(const std::string& plugin, const std::string& tool, const nlohmann::json& values);

    [[nodiscard]] std::vector<PluginTool> list() const;

private:
    [[nodiscard]] Object readAnswer(const nlohmann::json& in, const std::string& tool) const;

    Document& document_;
    Selection& selection_;
};

}  // namespace stageforge
