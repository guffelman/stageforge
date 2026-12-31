#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <utility>

namespace stageforge {

class FileLock {
public:
    [[nodiscard]] static std::optional<FileLock> tryTake(const std::filesystem::path& file);

    FileLock(FileLock&& other) noexcept : handle_(std::exchange(other.handle_, kNone)) {}
    FileLock& operator=(FileLock&& other) noexcept {
        std::swap(handle_, other.handle_);
        return *this;
    }
    ~FileLock();

private:
    static constexpr std::intptr_t kNone = -1;

    explicit FileLock(std::intptr_t handle) : handle_(handle) {}

    std::intptr_t handle_;
};

class ProjectLock {
public:
    explicit ProjectLock(std::filesystem::path folder) : folder_(std::move(folder)) {}

    [[nodiscard]] bool tryTake(const std::filesystem::path& root);
    void open(const std::filesystem::path& root, const std::function<void()>& change);
    [[nodiscard]] std::shared_ptr<const FileLock> held() const { return lock_; }

private:
    [[nodiscard]] std::filesystem::path fileOf(const std::filesystem::path& root) const;
    [[nodiscard]] std::shared_ptr<const FileLock> take(const std::filesystem::path& root);

    std::filesystem::path folder_;
    std::shared_ptr<const FileLock> lock_;
    std::map<std::filesystem::path, std::weak_ptr<const FileLock>> taken_;
};

}  // namespace stageforge
