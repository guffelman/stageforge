#pragma once

#include <filesystem>
#include <string>

#include "stagekit/framework/mod.hpp"

namespace stageforge {

class FlowWatch {
public:
    FlowWatch();

    void follow(const std::filesystem::path& script);
    void stop() { follow({}); }
    [[nodiscard]] stagekit::Mod prepare(stagekit::Mod mod);

    [[nodiscard]] const std::filesystem::path& script() const { return script_; }
    [[nodiscard]] const std::string& text() const { return text_; }
    [[nodiscard]] unsigned version() const { return version_; }

private:
    void read();

    std::filesystem::path script_;
    std::string text_;
    std::string copy_;
    unsigned version_ = 0;
};

}  // namespace stageforge
