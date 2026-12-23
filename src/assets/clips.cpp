#include "assets/clips.hpp"

#include <algorithm>
#include <cctype>
#include <format>
#include <ranges>
#include <set>

#include "stagekit/export/character.hpp"
#include "stagekit/import/blender.hpp"
#include "stagekit/import/motion.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "utility/safe_path.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kClipMagic = "J3D1bck1";
constexpr std::string_view kObjects = "/res/Object/";
constexpr std::size_t kJointsAt = 0x2C;
constexpr const char* kImportFolder = "animations/imported";

std::string extension(const fs::path& file) {
    std::string out = file.extension().string();
    std::ranges::transform(out, out.begin(), [](unsigned char c) { return std::tolower(c); });
    return out;
}

bool needsConverting(const std::string& type) { return type == ".fbx" || type == ".bvh"; }

GameFile gameFile(const std::string& path) {
    const std::size_t split = path.find(".arc/");
    if (split == std::string::npos) {
        stagekit::fail("{} does not name a file in the game", path);
    }
    return {path.substr(0, split + 4), path.substr(split + 5)};
}

void addClips(stagekit::GameData& game, const std::string& archive, std::size_t joints,
              std::vector<ClipInfo>& out) {
    for (const auto& [folder, files] : game.archive(archive).folders()) {
        for (const auto& [name, data] : files) {
            const stagekit::Reader in(data);
            if (in.hasMagic(kClipMagic) && in.at<std::uint16_t>(kJointsAt) == joints) {
                out.push_back({{archive, folder + "/" + name},
                               stagekit::JointAnimation::read(data).playback});
            }
        }
    }
}

std::string copyIn(const fs::path& file, const std::string& stem, const fs::path& folder) {
    const stagekit::Bytes data = stagekit::readFile(file);
    fs::create_directories(folder / kImportFolder);
    for (unsigned number = 1;; ++number) {
        const std::string name = number > 1 ? std::format("{} {}", stem, number) : stem;
        const std::string source =
            std::format("{}/{}{}", kImportFolder, name, file.extension().string());
        const fs::path target = folder / source;
        if (!fs::exists(target)) {
            fs::copy_file(file, target);
            return source;
        }
        if (stagekit::readFile(target) == data) {
            return source;
        }
    }
}

}  // namespace

bool isAnimationFile(const fs::path& file) {
    const std::string type = extension(file);
    return type == ".bck" || needsConverting(type);
}

std::vector<std::string> motionNames(const fs::path& file) {
    const std::string type = extension(file);
    if (type != ".glb" && type != ".gltf") {
        return {};
    }
    return stagekit::motionNames(file);
}

std::string importFile(const fs::path& file, const fs::path& folder) {
    const std::string type = extension(file);
    if (needsConverting(type)) {
        const stagekit::TemporaryFolder temporary;
        const fs::path converted = temporary.path() / "motion.glb";
        stagekit::importMotion(file, converted);
        return copyIn(converted, file.stem().string(), folder);
    }
    const fs::path relative = fs::absolute(file).lexically_relative(fs::absolute(folder));
    if (!relative.empty() && *relative.begin() != "..") {
        return relative.generic_string();
    }
    if (type == ".glb" || type == ".bck") {
        return copyIn(file, file.stem().string(), folder);
    }
    return localPath(fs::absolute(file).generic_string());
}

GameFile bodyFile(const ActorModel& model, const std::string& stage) {
    return resolveFile(model.parts.front().file, model.archive, stage);
}

std::vector<ClipInfo> findClips(stagekit::GameData& game, const ActorModel& model,
                                const std::string& stage) {
    const GameFile body = bodyFile(model, stage);
    const std::size_t joints = game.model(body.archive, body.file, stage).skeleton.joints.size();
    const std::string family = body.archive.substr(0, body.archive.size() - 4);
    std::set<std::string> archives{body.archive};
    for (const std::string& path : game.disc().files()) {
        if (path.starts_with(kObjects) && path.starts_with(family) && path.ends_with(".arc")) {
            archives.insert(path);
        }
    }
    if (!model.animation.empty()) {
        archives.insert(resolveFile(model.animation, model.archive, stage).archive);
    }
    std::vector<ClipInfo> out;
    for (const std::string& archive : archives) {
        addClips(game, archive, joints, out);
    }
    return out;
}

stagekit::JointAnimation readClip(stagekit::GameData& game, const GameFile& clip) {
    const std::string file = clip.file.substr(clip.file.rfind('/') + 1);
    return stagekit::JointAnimation::read(game.archive(clip.archive).get(file));
}

stagekit::JointAnimation readSwap(stagekit::GameData& game, const GameFile& clip, const Swap& swap,
                                  const std::string& stage, const fs::path& folder) {
    const bool loops = readClip(game, clip).playback.loops;
    if (swap.source.starts_with(kGameSource)) {
        stagekit::JointAnimation out =
            readClip(game, gameFile(swap.source.substr(kGameSource.size())));
        out.playback.loops = loops;
        return out;
    }
    const fs::path file = folder / swap.source;
    if (!fs::is_regular_file(file)) {
        stagekit::fail("{} is missing", file.string());
    }
    const stagekit::Skeleton skeleton =
        game.model(swap.model.archive, swap.model.file, stage).skeleton;
    const std::string type = extension(file);
    if (type == ".bck") {
        stagekit::JointAnimation out = stagekit::JointAnimation::read(stagekit::readFile(file));
        if (out.joints.size() != skeleton.joints.size()) {
            stagekit::fail("{} moves {} joints but this model has {}", file.filename().string(),
                           out.joints.size(), skeleton.joints.size());
        }
        return out;
    }
    if (type != ".blend") {
        return stagekit::readMotion(file, skeleton, loops, swap.motion);
    }
    const stagekit::TemporaryFolder temporary;
    const fs::path exported = temporary.path() / "motion.glb";
    stagekit::exportMotion(file, exported);
    return stagekit::readMotion(exported, skeleton, loops);
}

void writeBlend(stagekit::GameData& game, const ActorModel& model, const std::string& stage,
                const GameFile& clip, const stagekit::JointAnimation& animation,
                const fs::path& target) {
    const auto load = [&](const ActorPart& part) {
        const GameFile source = resolveFile(part.file, model.archive, stage);
        return game.model(source.archive, source.file, stage);
    };
    stagekit::Character character{load(model.parts.front()), {}};
    for (const ActorPart& part : model.parts | std::views::drop(1)) {
        const auto joint =
            part.joint.empty() ? std::nullopt : character.body.skeleton.find(part.joint);
        character.attachments.push_back({load(part), joint});
    }
    const stagekit::TemporaryFolder temporary;
    const fs::path file = temporary.path() / "character.glb";
    const std::string name = fs::path(clip.file).stem().string();
    const stagekit::Clip exported{name, animation};
    stagekit::writeCharacter(file, character, {&exported, 1});
    fs::create_directories(target.parent_path());
    const fs::path draft = temporary.path() / "character.blend";
    stagekit::makeBlend(file, draft);
    fs::copy_file(draft, target);
}

}  // namespace stageforge
