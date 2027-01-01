#pragma once

#include <filesystem>
#include <future>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "stagekit/link/live_suite.hpp"
#include "stagekit/utility/files.hpp"

namespace stageforge {

struct TestPhoto {
    std::string name;
    std::filesystem::path taken;
    std::filesystem::path saved;
    std::string change;
    std::string problem;
};

class TestPhotos {
public:
    explicit TestPhotos(std::filesystem::path folder) : folder_(std::move(folder)) {}

    void begin(std::filesystem::path saved);
    void update(const stagekit::LiveSuite& suite, long game);
    void keep(std::size_t test, std::size_t photo);

    [[nodiscard]] const std::vector<TestPhoto>& of(std::size_t test) const;
    [[nodiscard]] const std::filesystem::path& folder() const { return folder_; }
    [[nodiscard]] unsigned revision() const { return revision_; }

private:
    std::filesystem::path folder_;
    std::filesystem::path saved_;
    std::optional<stagekit::TemporaryFolder> run_;
    std::map<std::size_t, std::vector<TestPhoto>> taken_;
    std::map<std::size_t, std::vector<std::future<TestPhoto>>> taking_;
    unsigned revision_ = 0;
};

}  // namespace stageforge
