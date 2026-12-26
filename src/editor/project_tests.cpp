#include "editor/project_tests.hpp"

#include <format>

#include "scene/level.hpp"
#include "stagekit/level/scripts.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

constexpr std::string_view kNewTest = R"(local Test = require("stagekit_test")

local M = Test.new({ limit = 60 })

function M:testLinkCanWalk()
	local before = self:spot()
	self:walk(0)
	self:wait(1)
	self:stand()
	self:expect(self:farFrom(before) > 100, "Link to walk")
end

return M
)";

bool isTestFolder(std::string_view stage) {
    return stage == level::kTests || stage.ends_with(std::format("/{}", level::kTests));
}

}  // namespace

std::vector<stagekit::TestScript> pickTests(const ProjectFiles& files, std::string_view file,
                                            std::string_view name) {
    std::vector<stagekit::TestScript> out;
    for (const ScriptFile& script : files.scripts()) {
        const std::string path = std::format("{}/{}", script.stage, script.name);
        if (!isTestFolder(script.stage) || (!file.empty() && file != path)) {
            continue;
        }
        std::vector<std::string> tests = script.info.tests;
        if (!name.empty()) {
            std::erase_if(tests, [&](const std::string& test) { return test != name; });
        }
        if (!tests.empty()) {
            out.push_back(
                {path,
                 stagekit::readText(level::scriptFile(files.stage(script.stage), script.name)),
                 std::move(tests)});
        }
    }
    if (out.empty()) {
        stagekit::fail("there is no such test in this project");
    }
    return out;
}

std::string createTest(const std::filesystem::path& root, const std::string& title,
                       std::string_view text) {
    return level::createScript(root / level::kTests, title, text.empty() ? kNewTest : text);
}

}  // namespace stageforge
