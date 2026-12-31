#include "project/project_part.hpp"

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/json_text.hpp"

namespace stageforge {
namespace {

using nlohmann::json;

constexpr int kVersion = 1;

std::filesystem::path fileOf(const ProjectPart& part, const std::filesystem::path& root) {
    return root / (part.name + ".json");
}

}  // namespace

json readPart(const ProjectPart& part, const std::filesystem::path& root) {
    const std::filesystem::path file = fileOf(part, root);
    if (!std::filesystem::exists(file)) {
        return part.empty;
    }
    try {
        const json in = stagekit::parseJson(stagekit::readText(file));
        if (in.at("version").get<int>() > kVersion) {
            stagekit::fail("{} was saved by a newer stageforge, update to open it", file.string());
        }
        part.check(in.at(part.name));
        return in.at(part.name);
    } catch (const json::exception& error) {
        stagekit::fail("{} is damaged and was left as it is: {}", file.string(), error.what());
    }
}

void writePart(const ProjectPart& part, const std::filesystem::path& root, const json& held) {
    stagekit::replaceText(fileOf(part, root),
                          json{{"version", kVersion}, {part.name, held}}.dump(2) + "\n");
}

}  // namespace stageforge
