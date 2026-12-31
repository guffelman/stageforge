#include "world/lost_assets.hpp"

#include <exception>
#include <format>
#include <iostream>
#include <sstream>
#include <system_error>
#include <utility>

#include "stagekit/utility/files.hpp"
#include "utility/hash.hpp"

namespace stageforge {
namespace {

namespace fs = std::filesystem;

constexpr std::chrono::minutes kLasting{10};

std::uint64_t nameOf(const std::string& asset) { return Hash().add(asset).value(); }

std::chrono::sys_seconds now() {
    return std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now());
}

}  // namespace

LostAssets::LostAssets(fs::path file) : file_(std::move(file)) {
    std::error_code problem;
    if (!fs::is_regular_file(file_, problem)) {
        return;
    }
    try {
        const stagekit::Bytes bytes = stagekit::readFile(file_);
        std::istringstream text(std::string(bytes.begin(), bytes.end()));
        std::int64_t since = 0;
        std::uint64_t name = 0;
        while (text >> since >> name) {
            since_.emplace(name, Seconds(std::chrono::seconds(since)));
        }
    } catch (const std::exception& error) {
        std::cerr << std::format("the list of missing assets could not be read: {}\n",
                                 error.what());
    }
}

LostAssets::Loss LostAssets::lose(const std::string& asset) {
    const std::uint64_t name = nameOf(asset);
    const std::scoped_lock lock(mutex_);
    const auto [told, isUntold] = told_.try_emplace(name, Loss::New);
    if (isUntold) {
        const auto [since, isNew] = since_.try_emplace(name, now());
        isChanged_ = isChanged_ || isNew;
        told->second = now() - since->second >= kLasting ? Loss::Lasting : Loss::New;
    }
    return told->second;
}

void LostAssets::find(const std::string& asset) {
    const std::uint64_t name = nameOf(asset);
    const std::scoped_lock lock(mutex_);
    told_.erase(name);
    isChanged_ = since_.erase(name) > 0 || isChanged_;
}

void LostAssets::save() {
    const std::scoped_lock lock(mutex_);
    if (file_.empty() || !std::exchange(isChanged_, false)) {
        return;
    }
    std::string text;
    for (const auto& [name, since] : since_) {
        text += std::format("{} {}\n", since.time_since_epoch().count(), name);
    }
    try {
        fs::create_directories(file_.parent_path());
        stagekit::replaceFile(file_, stagekit::Bytes(text.begin(), text.end()));
    } catch (const std::exception& error) {
        std::cerr << std::format("the list of missing assets could not be saved: {}\n",
                                 error.what());
    }
}

}  // namespace stageforge
