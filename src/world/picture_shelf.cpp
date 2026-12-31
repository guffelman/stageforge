#include "world/picture_shelf.hpp"

#include <algorithm>
#include <format>
#include <iostream>
#include <string_view>
#include <system_error>
#include <utility>

#include "stagekit/utility/files.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

constexpr std::size_t kMostRunning = 3;
constexpr std::size_t kMadeBetweenTidies = 2000;
constexpr float kKeptShare = 0.8F;
constexpr std::string_view kKeptFolder = "kept-";

struct Kept {
    fs::file_time_type used;
    std::uintmax_t size = 0;
    fs::path path;
};

bool isKept(const fs::path& path) { return path.filename().string().starts_with(kKeptFolder); }

std::vector<fs::path> keptIn(const fs::path& folder) {
    std::vector<fs::path> out;
    std::error_code problem;
    for (fs::directory_iterator at(folder, problem), end; at != end && !problem;
         at.increment(problem)) {
        if (isKept(at->path())) {
            out.push_back(at->path());
        }
    }
    return out;
}

std::vector<Kept> filesIn(const fs::path& folder) {
    std::vector<Kept> out;
    std::error_code problem;
    for (fs::recursive_directory_iterator at(folder, problem), end; at != end && !problem;
         at.increment(problem)) {
        std::error_code gone;
        if (isKept(at->path())) {
            at.disable_recursion_pending();
            continue;
        }
        const Kept file{at->last_write_time(gone), at->file_size(gone), at->path()};
        if (!gone && at->is_regular_file(gone) && !gone) {
            out.push_back(file);
        }
    }
    return out;
}

std::uintmax_t keptBytes(const fs::path& folder) {
    std::uintmax_t total = 0;
    std::error_code problem;
    for (fs::recursive_directory_iterator at(folder, problem), end; at != end && !problem;
         at.increment(problem)) {
        std::error_code gone;
        const std::uintmax_t size = at->is_regular_file(gone) ? at->file_size(gone) : 0;
        total += !gone && isKept(at->path().parent_path()) ? size : 0;
    }
    return total;
}

bool dropOldest(const fs::path& folder, std::size_t limit) {
    std::vector<Kept> files = filesIn(folder);
    std::uintmax_t total = keptBytes(folder);
    for (const Kept& file : files) {
        total += file.size;
    }
    if (total <= limit) {
        return false;
    }
    bool isLess = false;
    std::ranges::sort(files, {}, &Kept::used);
    const auto wanted = static_cast<std::uintmax_t>(static_cast<double>(limit) * kKeptShare);
    for (const Kept& file : files) {
        if (total <= wanted) {
            break;
        }
        std::error_code gone;
        if (fs::remove(file.path, gone)) {
            total -= file.size;
            isLess = true;
        }
    }
    return isLess;
}

}  // namespace

void PictureShelf::setFolder(fs::path folder, std::size_t limit) {
    folder_ = std::move(folder);
    limit_ = limit;
}

void PictureShelf::setLimit(std::size_t limit) {
    limit_ = limit;
    tidy();
}

void PictureShelf::open(const std::string& game) {
    game_ = game;
    tidy();
}

void PictureShelf::close() {
    game_.clear();
    states_.clear();
    used_.clear();
    wishes_.clear();
    new_.clear();
    running_ = 0;
    made_ = 0;
    ++revision_;
}

void PictureShelf::tidy() {
    made_ = 0;
    errands_.later([this, folder = folder_, limit = limit_](const stagekit::IWorlds&) -> Finish {
        if (!dropOldest(folder, limit)) {
            return {};
        }
        return [this] {
            ++evictions_;
            ++revision_;
        };
    });
}

std::string PictureShelf::fileOf(std::uint64_t name) const {
    const std::string text = std::format("{:016x}", name);
    return std::format("{}/{}/{}.png", game_, text.substr(0, 2), text);
}

std::string PictureShelf::keptFile(const std::string& set, const std::string& name) const {
    return std::format("{}/{}{}/{}.png", game_, kKeptFolder, set, name);
}

std::string PictureShelf::olderSet(const std::string& family, const std::string& set,
                                   const std::string& name) const {
    std::string best;
    fs::file_time_type newest = fs::file_time_type::min();
    for (const fs::path& path : keptIn(folder_ / game_)) {
        const std::string old = path.filename().string().substr(kKeptFolder.size());
        std::error_code problem;
        const auto painted = fs::last_write_time(folder_ / keptFile(old, name), problem);
        if (!problem && old != set && old.starts_with(family) && painted > newest) {
            best = old;
            newest = painted;
        }
    }
    return best;
}

void PictureShelf::use(const std::string& file) {
    if (!used_.insert(file).second) {
        return;
    }
    errands_.whenIdle([path = folder_ / file](const stagekit::IWorlds&) -> Finish {
        std::error_code gone;
        fs::last_write_time(path, fs::file_time_type::clock::now(), gone);
        return {};
    });
}

void PictureShelf::drop(const std::string& file) {
    forget(file);
    errands_.later([path = folder_ / file](const stagekit::IWorlds&) -> Finish {
        std::error_code gone;
        fs::remove(path, gone);
        return {};
    });
}

void PictureShelf::keepOnly(std::set<std::string> sets) {
    errands_.later(
        [folder = folder_ / game_, sets = std::move(sets)](const stagekit::IWorlds&) -> Finish {
            for (const fs::path& path : keptIn(folder)) {
                if (!sets.contains(path.filename().string().substr(kKeptFolder.size()))) {
                    fs::remove_all(path);
                }
            }
            return {};
        });
}

void PictureShelf::put(const std::string& file, State state) {
    states_[file] = state;
    if (++made_ >= kMadeBetweenTidies) {
        tidy();
    }
}

PictureShelf::State savePicture(const std::function<NamedPicture()>& paint) {
    try {
        const auto [path, image] = paint();
        const stagekit::Bytes bytes = image.png(stagekit::PngFormat::Rgba);
        fs::create_directories(path.parent_path());
        stagekit::replaceFile(path, bytes);
    } catch (const std::exception& error) {
        std::cerr << std::format("a map picture could not be saved: {}\n", error.what());
        return PictureShelf::State::Failed;
    }
    return PictureShelf::State::Ready;
}

PictureShelf::State savePicture(const fs::path& path,
                                const std::function<stagekit::Image()>& paint) {
    return savePicture([&] { return NamedPicture{path, paint()}; });
}

PictureShelf::State PictureShelf::state(const std::string& file) {
    State& state = states_[file];
    if (state == State::None || state == State::Ready) {
        std::error_code problem;
        state = fs::is_regular_file(folder_ / file, problem) ? State::Ready : State::None;
        if (state == State::None) {
            used_.erase(file);
        }
    }
    return state;
}

void PictureShelf::want(const std::string& owner, std::vector<Wish> nearestFirst) {
    std::ranges::reverse(nearestFirst);
    wishes_[owner] = std::move(nearestFirst);
    start();
}

void PictureShelf::start() {
    while (running_ < kMostRunning) {
        const auto next = std::ranges::max_element(
            wishes_, {}, [](const auto& entry) { return entry.second.size(); });
        if (next == wishes_.end() || next->second.empty()) {
            return;
        }
        Wish wish = std::move(next->second.back());
        next->second.pop_back();
        if (state(wish.name) == State::None) {
            run(std::move(wish));
        }
    }
}

void PictureShelf::run(Wish wish) {
    ++running_;
    states_[wish.name] = State::Waiting;
    errands_.later([this, path = folder_ / wish.name,
                    wish = std::move(wish)](const stagekit::IWorlds& worlds) -> Finish {
        const State result = savePicture(path, [&] { return wish.paint(worlds); });
        return [this, name = wish.name, result] {
            --running_;
            states_[name] = result;
            new_.push_back(name);
            ++revision_;
            if (++made_ >= kMadeBetweenTidies) {
                tidy();
            }
            start();
        };
    });
}

std::vector<std::string> PictureShelf::takeNew() { return std::exchange(new_, {}); }

}  // namespace stageforge
