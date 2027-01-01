#pragma once

#include <chrono>
#include <filesystem>
#include <future>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "editor/editor.hpp"

namespace stageforge {

class Recovery {
public:
    struct Kept {
        std::filesystem::path folder;
        UnsavedWork work;
        std::chrono::minutes age{};
        FileStates changed;
        std::filesystem::path aside;
    };

    Recovery(Editor& editor, std::filesystem::path folder)
        : editor_(editor), folder_(std::move(folder)) {}

    void open();
    void update();
    void takeBack();
    void drop();
    void leave();
    void stopTaking();

    [[nodiscard]] const Kept* offer() const { return offer_ && !taking_ ? &*offer_ : nullptr; }
    [[nodiscard]] const std::string& problem() const { return problem_; }

private:
    using Clock = std::chrono::steady_clock;

    [[nodiscard]] bool isKeeping() const { return !slot_.empty() && !offer_; }
    void readOffer();
    void finishTaking();
    void askIfChanged();
    void keep();
    void clear();
    void setAside(const std::filesystem::path& aside);
    void copyChanged() const;
    void restoreStage();
    bool removeRestored();
    [[nodiscard]] std::filesystem::path freeFolder(std::string_view kind) const;

    Editor& editor_;
    std::filesystem::path folder_;
    std::filesystem::path slot_;
    std::optional<Kept> offer_;
    std::map<std::filesystem::path, std::filesystem::path> restored_;
    std::string problem_;
    bool taking_ = false;
    unsigned copies_ = 0;
    std::optional<unsigned> seen_;
    std::optional<unsigned> pending_;
    Clock::time_point written_;
    std::future<void> writing_;
    bool hasFailed_ = false;
};

}  // namespace stageforge
