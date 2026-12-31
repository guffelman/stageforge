#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "stagekit/formats/image.hpp"
#include "world/errands.hpp"

namespace stageforge {

class PictureShelf {
public:
    using Paint = std::function<stagekit::Image(const stagekit::IWorlds&)>;
    enum class State : std::uint8_t { None, Waiting, Ready, Failed };
    struct Wish {
        std::string name;
        Paint paint;
    };

    explicit PictureShelf(IErrands& errands) : errands_(errands) {}

    void setFolder(std::filesystem::path folder, std::size_t limit);
    void setLimit(std::size_t limit);
    void open(const std::string& game);
    void close();
    void want(const std::string& owner, std::vector<Wish> nearestFirst);

    [[nodiscard]] std::string fileOf(std::uint64_t name) const;
    [[nodiscard]] std::string keptFile(const std::string& set, const std::string& name) const;
    [[nodiscard]] const std::filesystem::path& folder() const { return folder_; }
    [[nodiscard]] std::size_t limit() const { return limit_; }
    [[nodiscard]] State state(const std::string& file);
    void put(const std::string& file, State state);
    void forget(const std::string& file) { states_.erase(file); }
    void drop(const std::string& file);
    [[nodiscard]] std::string olderSet(const std::string& family, const std::string& set,
                                       const std::string& name) const;
    void use(const std::string& file);
    void keepOnly(std::set<std::string> sets);
    [[nodiscard]] bool busy() const { return running_ > 0; }
    [[nodiscard]] unsigned revision() const { return revision_; }
    [[nodiscard]] unsigned evictions() const { return evictions_; }
    [[nodiscard]] std::vector<std::string> takeNew();

private:
    void start();
    void run(Wish wish);
    void tidy();

    IErrands& errands_;
    std::filesystem::path folder_;
    std::size_t limit_ = 0;
    std::string game_;
    std::unordered_map<std::string, State> states_;
    std::unordered_set<std::string> used_;
    std::map<std::string, std::vector<Wish>> wishes_;
    std::vector<std::string> new_;
    std::size_t running_ = 0;
    std::size_t made_ = 0;
    unsigned revision_ = 0;
    unsigned evictions_ = 0;
};

struct NamedPicture {
    std::filesystem::path path;
    stagekit::Image image;
};

[[nodiscard]] PictureShelf::State savePicture(const std::function<NamedPicture()>& paint);
[[nodiscard]] PictureShelf::State savePicture(const std::filesystem::path& path,
                                              const std::function<stagekit::Image()>& paint);

}  // namespace stageforge
