#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>

namespace stageforge {

class LostAssets {
public:
    enum class Loss : std::uint8_t { New, Lasting };

    LostAssets() = default;
    explicit LostAssets(std::filesystem::path file);

    [[nodiscard]] Loss lose(const std::string& asset);
    void find(const std::string& asset);
    void save();

private:
    using Seconds = std::chrono::sys_seconds;

    std::filesystem::path file_;
    std::mutex mutex_;
    std::map<std::uint64_t, Seconds> since_;
    std::unordered_map<std::uint64_t, Loss> told_;
    bool isChanged_ = false;
};

}  // namespace stageforge
