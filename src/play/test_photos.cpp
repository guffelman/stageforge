#include "play/test_photos.hpp"

#include <chrono>
#include <utility>

#include "stagekit/play/test_photo.hpp"
#include "stagekit/project/scripts.hpp"

namespace stageforge {
namespace {

using namespace std::chrono_literals;
namespace fs = std::filesystem;

std::string scriptOf(const stagekit::SuiteTest& test) {
    std::string file = test.file;
    if (const std::string own = std::string(stagekit::kTests) + "/"; file.starts_with(own)) {
        file.erase(0, own.size());
    }
    return file;
}

TestPhoto takePhoto(const std::string& name, const std::string& file, const std::string& test,
                    const fs::path& folder, long game, const fs::path& saved) {
    TestPhoto photo{.name = name};
    try {
        photo.taken = stagekit::safePath(folder, stagekit::play::photoFile(file, test, name));
        const stagekit::play::SavedPhoto before =
            stagekit::play::savedPhoto(saved, file, test, name);
        if (fs::exists(before.file)) {
            photo.saved = photo.taken.parent_path() / "saved" / photo.taken.filename();
            fs::create_directories(photo.saved.parent_path());
            fs::copy_file(before.file, photo.saved, fs::copy_options::overwrite_existing);
        }
        photo.change = stagekit::play::takeTestPhoto(game, photo.taken, before);
    } catch (const std::exception& error) {
        photo.problem = error.what();
    }
    return photo;
}

}  // namespace

void TestPhotos::begin(fs::path saved) {
    taking_.clear();
    taken_.clear();
    saved_ = std::move(saved);
    fs::create_directories(folder_);
    run_.emplace(folder_);
    ++revision_;
}

void TestPhotos::update(const stagekit::LiveSuite& suite, long game) {
    if (!run_) {
        return;
    }
    for (std::size_t test = 0; test < suite.tests().size(); ++test) {
        const std::vector<std::string>& photos = suite.tests()[test].photos;
        std::vector<std::future<TestPhoto>>& taking = taking_[test];
        while (taking.size() < photos.size()) {
            const std::string& name = photos[taking.size()];
            taking.push_back(std::async(std::launch::async, takePhoto, name,
                                        scriptOf(suite.tests()[test]), suite.tests()[test].name,
                                        run_->path(), game, saved_));
        }
        std::vector<TestPhoto>& taken = taken_[test];
        while (taken.size() < taking.size() &&
               taking[taken.size()].wait_for(0s) == std::future_status::ready) {
            taken.push_back(taking[taken.size()].get());
            ++revision_;
        }
    }
}

void TestPhotos::keep(std::size_t test, std::size_t photo) {
    TestPhoto& kept = taken_.at(test).at(photo);
    fs::copy_file(kept.taken, saved_ / kept.taken.filename(), fs::copy_options::overwrite_existing);
    kept.saved = kept.taken;
    kept.change.clear();
    ++revision_;
}

const std::vector<TestPhoto>& TestPhotos::of(std::size_t test) const {
    static const std::vector<TestPhoto> kNone;
    const auto found = taken_.find(test);
    return found != taken_.end() ? found->second : kNone;
}

}  // namespace stageforge
