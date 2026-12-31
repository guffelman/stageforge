#include "project/project_lock.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>

#include <cerrno>
#endif

#include <format>
#include <string>
#include <system_error>

#include "stagekit/utility/error.hpp"
#include "stagekit/utility/xxhash64.hpp"

namespace stageforge {

namespace fs = std::filesystem;

#ifdef _WIN32

std::optional<FileLock> FileLock::tryTake(const fs::path& file) {
    const HANDLE handle = CreateFileW(file.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS,
                                      FILE_ATTRIBUTE_NORMAL, nullptr);
    if (handle != INVALID_HANDLE_VALUE) {
        return FileLock(reinterpret_cast<std::intptr_t>(handle));
    }
    const DWORD problem = GetLastError();
    if (problem == ERROR_SHARING_VIOLATION) {
        return std::nullopt;
    }
    throw fs::filesystem_error("the project could not be locked", file,
                               {static_cast<int>(problem), std::system_category()});
}

FileLock::~FileLock() {
    if (handle_ != kNone) {
        CloseHandle(reinterpret_cast<HANDLE>(handle_));
    }
}

#else

std::optional<FileLock> FileLock::tryTake(const fs::path& file) {
    const int handle = ::open(file.c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600);
    if (handle < 0) {
        throw fs::filesystem_error("the project could not be locked", file,
                                   {errno, std::generic_category()});
    }
    FileLock out(handle);
    if (::flock(handle, LOCK_EX | LOCK_NB) == 0) {
        return out;
    }
    if (errno != EWOULDBLOCK) {
        throw fs::filesystem_error("the project could not be locked", file,
                                   {errno, std::generic_category()});
    }
    return std::nullopt;
}

FileLock::~FileLock() {
    if (handle_ != kNone) {
        ::close(static_cast<int>(handle_));
    }
}

#endif

fs::path ProjectLock::fileOf(const fs::path& root) const {
    const std::string name = fs::weakly_canonical(root).generic_string();
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(name.data());
    return folder_ / std::format("{:016x}", stagekit::xxHash64({bytes, name.size()}));
}

std::shared_ptr<const FileLock> ProjectLock::take(const fs::path& root) {
    const fs::path file = fileOf(root);
    std::weak_ptr<const FileLock>& taken = taken_[file];
    if (auto known = taken.lock()) {
        return known;
    }
    fs::create_directories(folder_);
    std::optional<FileLock> next = FileLock::tryTake(file);
    if (!next) {
        return nullptr;
    }
    auto out = std::make_shared<const FileLock>(std::move(*next));
    taken = out;
    return out;
}

bool ProjectLock::tryTake(const fs::path& root) {
    std::shared_ptr<const FileLock> next = take(root);
    if (!next) {
        return false;
    }
    lock_ = std::move(next);
    return true;
}

void ProjectLock::open(const fs::path& root, const std::function<void()>& change) {
    std::shared_ptr<const FileLock> next = take(root);
    if (!next) {
        stagekit::fail("{} is open in another Stageforge window. Close it there first",
                       root.filename().string());
    }
    change();
    lock_ = std::move(next);
}

}  // namespace stageforge
