#include "editor/recovery.hpp"

#include <algorithm>
#include <format>
#include <nlohmann/json.hpp>
#include <utility>

#include "courage/level/stage_file.hpp"
#include "stagekit/utility/error.hpp"
#include "stagekit/utility/files.hpp"
#include "stagekit/utility/new_file.hpp"
#include "utility/hash.hpp"

namespace stageforge {
namespace {

using namespace std::chrono_literals;
using nlohmann::json;
namespace fs = std::filesystem;

constexpr auto kBetweenCopies = 2s;
constexpr int kVersion = 1;
constexpr std::string_view kKept = "kept.json";
constexpr std::string_view kDamaged = "damaged";
constexpr std::string_view kReplaced = "replaced";

std::string slotOf(const fs::path& project) {
    const fs::path root = fs::weakly_canonical(project);
    return std::format("{}-{:016x}", root.filename().string(),
                       Hash().add(root.generic_string()).value());
}

FileStates readStates(const json& in) {
    FileStates out;
    for (const auto& [name, state] : in.items()) {
        out[name] = state.is_null() ? FileState() : state.get<std::uint64_t>();
    }
    return out;
}

void removeAllBut(const fs::path& slot, const std::string& copy) {
    for (const auto& entry : fs::directory_iterator(slot)) {
        const fs::path name = entry.path().filename();
        if (name != kKept && name != copy) {
            fs::remove_all(entry.path());
        }
    }
}

void writeCopy(const fs::path& slot, const std::string& copy, const Writer& write, json about) {
    try {
        fs::remove_all(slot / copy);
        write(slot / copy);
        about["version"] = kVersion;
        about["copy"] = copy;
        stagekit::replaceText(slot / kKept, about.dump(2) + "\n");
    } catch (const std::exception&) {
        std::error_code ignored;
        fs::remove_all(slot / copy, ignored);
        throw;
    }
    removeAllBut(slot, copy);
}

}  // namespace

void Recovery::open() {
    problem_.clear();
    try {
        leave();
        offer_.reset();
        taking_ = false;
        copies_ = 0;
        slot_ = folder_ / slotOf(editor_.document().project().root());
        fs::create_directories(slot_);
        readOffer();
    } catch (const std::exception& error) {
        slot_.clear();
        problem_ = std::format("Changes cannot be kept in case of a crash: {}", error.what());
    }
}

void Recovery::readOffer() {
    const fs::path file = slot_ / kKept;
    if (!fs::exists(file)) {
        return;
    }
    try {
        const json in = json::parse(stagekit::readText(file));
        if (in.at("version") != kVersion) {
            stagekit::fail("it was kept by another version of stageforge");
        }
        const auto copy = in.at("copy").get<std::string>();
        copies_ = static_cast<unsigned>(std::stoul(copy));
        const fs::path folder = stagekit::safePath(slot_, copy);
        if (!fs::is_directory(folder)) {
            stagekit::fail("{} is missing", folder.string());
        }
        Kept kept{.folder = folder,
                  .work = {in.at("stage").get<std::string>(), in.at("script").get<std::string>(),
                           readStates(in.at("madeFrom"))},
                  .age = std::chrono::duration_cast<std::chrono::minutes>(
                      fs::file_time_type::clock::now() - fs::last_write_time(file)),
                  .aside = freeFolder(kReplaced)};
        kept.changed = editor_.document().changedSince(kept.folder, kept.work);
        offer_ = std::move(kept);
    } catch (const std::exception& error) {
        const fs::path aside = freeFolder(kDamaged);
        setAside(aside);
        problem_ = std::format("Unsaved changes from last time are damaged and are now in {}: {}",
                               aside.string(), error.what());
    }
}

void Recovery::update() {
    if (taking_) {
        finishTaking();
    } else if (isKeeping()) {
        try {
            keep();
        } catch (const std::exception& error) {
            if (!std::exchange(hasFailed_, true)) {
                stagekit::fail("changes cannot be kept in case of a crash: {}", error.what());
            }
        }
    }
}

void Recovery::takeBack() {
    if (!offer_) {
        return;
    }
    askIfChanged();
    try {
        restoreStage();
        const std::string& stage = offer_->work.stage;
        if (!stage.empty() && editor_.scene().stage() != stage) {
            editor_.open(stage);
        }
    } catch (const std::exception&) {
        stopTaking();
        throw;
    }
    taking_ = true;
}

void Recovery::askIfChanged() {
    const FileStates shown = std::exchange(
        offer_->changed, editor_.document().changedSince(offer_->folder, offer_->work));
    const auto isShown = [&shown](const auto& file) {
        const auto found = shown.find(file.first);
        return found != shown.end() && found->second == file.second;
    };
    if (!std::ranges::all_of(offer_->changed, isShown)) {
        stagekit::fail("the saved project changed just now, look at the question once more");
    }
}

void Recovery::restoreStage() {
    const fs::path stage = offer_->folder / offer_->work.stage;
    if (offer_->work.stage.empty() || !stagekit::level::isCustomStage(stage)) {
        return;
    }
    const fs::path& root = editor_.document().project().root();
    for (const auto& entry : fs::recursive_directory_iterator(stage)) {
        const fs::path file = root / entry.path().lexically_relative(offer_->folder);
        if (entry.is_regular_file() && !fs::exists(file) &&
            stagekit::createFile(file, stagekit::readFile(entry.path()))) {
            restored_[file] = entry.path();
        }
    }
    askIfChanged();
    editor_.listOwnStages();
}

bool Recovery::removeRestored() {
    const auto restored = std::exchange(restored_, {});
    for (const auto& [file, copy] : restored) {
        if (stateOf(file) == stateOf(copy)) {
            fs::remove(file);
        }
    }
    return !restored.empty();
}

void Recovery::stopTaking() {
    taking_ = false;
    if (removeRestored()) {
        editor_.listOwnStages();
        offer_->changed = editor_.document().changedSince(offer_->folder, offer_->work);
    }
}

void Recovery::finishTaking() {
    Document& document = editor_.document();
    const std::string& stage = offer_->work.stage;
    if (!stage.empty() && !document.isReady(stage)) {
        if (document.isOpen() && document.scene().stage() != stage) {
            stopTaking();
        }
        return;
    }
    try {
        askIfChanged();
        copyChanged();
    } catch (const std::exception&) {
        stopTaking();
        throw;
    }
    taking_ = false;
    if (!std::exchange(restored_, {}).empty()) {
        document.noteUnbuilt(stage);
    }
    const Kept kept = *std::exchange(offer_, std::nullopt);
    try {
        document.takeBack(kept.folder, kept.work);
    } catch (const std::exception& error) {
        const fs::path aside = freeFolder(kDamaged);
        setAside(aside);
        stagekit::fail("some unsaved changes could not be brought back, they are in {}: {}",
                       aside.string(), error.what());
    }
}

void Recovery::keep() {
    if (writing_.valid()) {
        if (writing_.wait_for(0s) != std::future_status::ready) {
            return;
        }
        writing_.get();
        seen_ = pending_;
        hasFailed_ = false;
    }
    const Document& document = editor_.document();
    if (!document.unsaved()) {
        clear();
        return;
    }
    const unsigned now = document.editRevision();
    if (seen_ == now || Clock::now() - written_ < kBetweenCopies) {
        return;
    }
    pending_ = now;
    written_ = Clock::now();
    const UnsavedWork work = document.unsavedWork();
    writing_ = std::async(
        std::launch::async, writeCopy, slot_, std::to_string(++copies_), document.unsavedWriter(),
        json{{"stage", work.stage}, {"script", work.script}, {"madeFrom", work.madeFrom}});
}

void Recovery::drop() {
    stopTaking();
    if (offer_ && !offer_->changed.empty()) {
        setAside(offer_->aside);
    }
    offer_.reset();
    clear();
}

void Recovery::leave() {
    removeRestored();
    if (isKeeping()) {
        clear();
    }
}

void Recovery::clear() {
    if (writing_.valid()) {
        writing_.wait();
        writing_ = {};
    }
    seen_.reset();
    if (fs::exists(slot_ / kKept)) {
        fs::remove(slot_ / kKept);
        removeAllBut(slot_, {});
    }
}

void Recovery::copyChanged() const {
    for (const auto& [name, state] : offer_->changed) {
        if (state) {
            const fs::path to = offer_->aside / name;
            fs::create_directories(to.parent_path());
            fs::copy_file(editor_.document().project().root() / name, to,
                          fs::copy_options::overwrite_existing);
        }
    }
}

fs::path Recovery::freeFolder(std::string_view kind) const {
    const std::string first = std::format("{}-{}", slot_.string(), kind);
    fs::path out = first;
    for (int number = 2; fs::exists(out); ++number) {
        out = std::format("{}-{}", first, number);
    }
    return out;
}

void Recovery::setAside(const fs::path& aside) {
    fs::create_directories(aside);
    for (const auto& entry : fs::directory_iterator(slot_)) {
        fs::rename(entry.path(), aside / entry.path().filename());
    }
}

}  // namespace stageforge
